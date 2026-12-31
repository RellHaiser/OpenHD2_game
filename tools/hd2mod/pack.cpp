// hd2mod pack and new: a mod's folder as an archive, and a folder to begin with.
//
// The archive is in the original's format ISD1, as rw_data/tools/dta_pack.py describes it, without a key as the Mods folder needs it.
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>

#include "commands.h"
#include "common/toml_file.h"
#include "game_folder.h"
#include "game/version_text.h"

namespace {

constexpr size_t BLOCK_SIZE = 0x8000;                   // of the data in a block
constexpr uint64_t LARGEST_ARCHIVE = 0x7FFFFFFF;        // the places in it are signed 32-bit numbers
constexpr size_t LONGEST_NAME = 259;
constexpr size_t FILE_HEADER = 0x20, TABLE_ENTRY = 0x1C, TABLE_NAME = 16;
constexpr uint16_t CHECKSUM_SEED = 0xFF, WHOLE_BLOCKS = 0x8000;
constexpr uint32_t ATTRIBUTE_ARCHIVE = 0x20;
constexpr char STORED = 0, LZSS = 1;

// --- one block ---------------------------------------------------------------------------------------------------------

// The LZSS of the original's archives: groups of 16 items behind a big-endian word of their flags, the first in the highest bit. 0: a byte
// as it is. 1: DDDDDDDD DDDDLLLL, L + 3 bytes from D bytes back; with D = 0 00 0H LL BB, the byte BB HLL + 16 times. (Such a stream
// begins with a 1 elsewhere. Here that is the block's type, and in the table of them.)
constexpr size_t WINDOW = 4095, SHORTEST = 3, LONGEST = 18, SHORTEST_RUN = 16, LONGEST_RUN = 0xFFF + SHORTEST_RUN;

class C_Compressor {
public:
    // `data` compressed; empty when that is not smaller.
    std::string Compress(Bytes data)
    {
        m_first.assign(HASHES, -1);
        m_before.assign(data.size(), -1);
        std::string out(2, '\0');
        size_t flagsAt = 0, items = 0, at = 0;
        unsigned flags = 0;
        const auto writeFlags = [&] {
            out[flagsAt] = static_cast<char>(flags >> 8);
            out[flagsAt + 1] = static_cast<char>(flags);
        };
        while (at < data.size()) {
            if (items == 16) {
                writeFlags();
                flagsAt = out.size();
                out.append(2, '\0');
                items = 0;
                flags = 0;
                if (out.size() > data.size())
                    return {};
            }
            ++items;
            size_t length = 1;
            const size_t run = CountRun(data, at);
            size_t distance = 0;
            if (run >= SHORTEST_RUN) {
                const size_t more = run - SHORTEST_RUN;
                out += {'\0', static_cast<char>(more >> 8), static_cast<char>(more), data[at]};
                length = run;
            } else if (const size_t match = FindMatch(data, at, distance)) {
                const size_t code = distance << 4 | (match - SHORTEST);
                out += {static_cast<char>(code >> 8), static_cast<char>(code)};
                length = match;
            } else {
                out += data[at];
            }
            flags = flags << 1 | (length > 1);
            // (Of a long run only its end can begin a match that is worth it.)
            for (size_t i = length > LONGEST ? length - LONGEST : 0; i < length; ++i)
                Remember(data, at + i);
            at += length;
        }
        flags <<= 16 - items;
        writeFlags();
        return out.size() < data.size() ? out : std::string();
    }

private:
    static constexpr size_t HASHES = 0x4000;
    static constexpr int TRIES = 48;

    static size_t Hash(Bytes data, size_t at)
    {
        const auto byte = [&](size_t i) { return static_cast<uint32_t>(static_cast<unsigned char>(data[at + i])); };
        return (byte(0) | byte(1) << 8 | byte(2) << 16) * 2654435761u >> 18;
    }
    void Remember(Bytes data, size_t at)
    {
        if (at + SHORTEST > data.size())
            return;
        int &first = m_first[Hash(data, at)];
        m_before[at] = first;
        first = static_cast<int>(at);
    }
    static size_t CountRun(Bytes data, size_t at)
    {
        const size_t most = std::min(LONGEST_RUN, data.size() - at);
        size_t length = 1;
        while (length < most && data[at + length] == data[at])
            ++length;
        return length;
    }
    size_t FindMatch(Bytes data, size_t at, size_t &distance) const
    {
        const size_t most = std::min(LONGEST, data.size() - at);
        size_t best = 0;
        if (most < SHORTEST)
            return 0;
        int from = m_first[Hash(data, at)];
        for (int tries = 0; tries < TRIES && from >= 0 && at - static_cast<size_t>(from) <= WINDOW && best < most; ++tries) {
            const size_t start = static_cast<size_t>(from);
            size_t length = 0;
            while (length < most && data[start + length] == data[at + length])
                ++length;
            if (length > best) {
                best = length;
                distance = at - start;
            }
            from = m_before[start];
        }
        return best >= SHORTEST ? best : 0;
    }

    std::vector<int> m_first, m_before;                 // the last place of each hash, and of each place the one before
};

// --- the archive ---------------------------------------------------------------------------------------------------------

uint16_t Checksum(Bytes data, uint16_t sum = CHECKSUM_SEED)
{
    for (const char c : data) {
        const auto byte = static_cast<uint8_t>(c);
        sum = static_cast<uint16_t>(sum + byte);
        sum ^= static_cast<uint8_t>(~byte);
    }
    return sum;
}

template <class T> void Append(std::string &data, T value) { data.append(reinterpret_cast<const char *>(&value), sizeof value); }

struct S_PackFile {
    std::string name;                                   // "Tables\\OpenHD2\\items.toml"
    fs::path path;
};
struct S_Packed {
    std::string upperName;
    uint32_t hash, header, data;                        // its places in the archive
};

uint64_t FileTime(const fs::path &path)
{
    // (100 ns since 1601. The clock of the files is another one in every library: what they are apart is asked of the two clocks.)
    std::error_code error;
    const fs::file_time_type time = fs::last_write_time(path, error);
    if (error)
        return 0;
    const auto age = fs::file_time_type::clock::now() - time;
    const auto written = std::chrono::system_clock::now() - std::chrono::duration_cast<std::chrono::system_clock::duration>(age);
    const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(written.time_since_epoch()).count();
    return static_cast<uint64_t>(seconds) * 10000000 + 116444736000000000;
}

void AddFolder(std::vector<S_PackFile> &files, const fs::path &folder, const std::string &inside, const fs::path &archive, Problems &problems)
{
    for (const fs::directory_entry &entry : ListFolder(folder)) {
        std::string name;
        std::error_code error;
        try {
            name = inside + entry.path().filename().string();
        } catch (const std::exception &) {              // (not in Windows' code page)
            problems.push_back("a name in " + folder.string() + " has characters that the game cannot use");
            continue;
        }
        if (entry.is_directory(error)) {
            AddFolder(files, entry.path(), name + "\\", archive, problems);
            continue;
        }
        if (fs::equivalent(entry.path(), archive, error))
            continue;
        const bool twice = std::any_of(files.begin(), files.end(), [&name](const S_PackFile &file) { return SameName(file.name, name); });
        if (name.size() > LONGEST_NAME)
            problems.push_back(name + ": the name has more than 259 characters");
#ifndef _WIN32
        else if (!IsPlain(name))                        // (elsewhere the names are in the code page that the game has)
            problems.push_back(name + ": the name has other than plain characters, which the game cannot use");
#endif
        else if (twice)
            problems.push_back(name + " is there twice: for the game capital letters make no difference");
        else
            files.push_back({name, entry.path()});
    }
}

class C_ArchiveWriter {
public:
    C_ArchiveWriter(const fs::path &path, bool compress) : m_path(path), m_file(path, std::ios::binary), m_compress(compress)
    {
        Write(std::string("ISD1") + std::string(20, '\0'));
    }

    void Add(const S_PackFile &file)
    {
        const std::string content = ReadDiskFile(file.path);
        if (content.size() > LARGEST_ARCHIVE)
            throw TooLarge();
        const size_t count = std::max<size_t>((content.size() + BLOCK_SIZE - 1) / BLOCK_SIZE, 1);     // (an empty file has an empty one)
        std::string sizes, types, blocks;
        for (size_t i = 0; i < count; ++i) {
            const Bytes block = Part(content, i * BLOCK_SIZE, BLOCK_SIZE);
            const std::string packed = m_compress ? m_compressor.Compress(block) : std::string();
            const Bytes stored = packed.empty() ? block : Bytes(packed);
            Append(sizes, static_cast<uint32_t>(stored.size() | static_cast<uint32_t>(Checksum(stored)) << 16));
            types += packed.empty() ? STORED : LZSS;
            blocks += stored;
        }
        const size_t tables = FILE_HEADER + file.name.size() + sizes.size() + types.size();
        S_Packed entry;
        entry.upperName = file.name;
        for (char &c : entry.upperName)
            c = c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
        uint16_t sum = 0;
        for (const char c : entry.upperName)
            sum = static_cast<uint16_t>(sum + static_cast<uint8_t>(c));
        entry.hash = static_cast<uint32_t>(file.name.size()) << 16 | sum;
        entry.header = static_cast<uint32_t>(m_size);
        entry.data = static_cast<uint32_t>(m_size + tables);

        std::string header;
        Append(header, static_cast<uint32_t>(tables + blocks.size()));
        Append(header, ATTRIBUTE_ARCHIVE);
        Append(header, FileTime(file.path));
        Append(header, static_cast<uint32_t>(content.size()));
        Append(header, static_cast<uint32_t>(count));
        Append(header, uint32_t{0});
        Append(header, static_cast<uint16_t>(file.name.size() | WHOLE_BLOCKS));
        Append(header, Checksum(types, Checksum(sizes, Checksum(file.name))));
        const uint32_t checksum = Checksum(header);
        std::memcpy(&header[0x18], &checksum, sizeof checksum);
        m_entries.push_back(std::move(entry));
        Write(header + file.name + sizes + types + blocks);
    }

    uint64_t Finish()
    {
        std::sort(m_entries.begin(), m_entries.end(), [](const S_Packed &a, const S_Packed &b) {
            return a.hash != b.hash ? a.hash < b.hash : a.upperName < b.upperName;
        });
        std::string table;
        for (const S_Packed &entry : m_entries) {
            Append(table, entry.hash);
            Append(table, entry.header);
            Append(table, entry.data);
            std::string name = entry.upperName.size() > TABLE_NAME ? entry.upperName.substr(entry.upperName.size() - TABLE_NAME) : entry.upperName;
            name.resize(TABLE_NAME);
            table += name;
        }
        std::string header = "ISD1";
        Append(header, static_cast<uint32_t>(m_entries.size()));
        Append(header, static_cast<uint32_t>(m_size));
        Append(header, static_cast<uint32_t>(table.size()));
        Append(header, static_cast<uint32_t>(Checksum(table)));
        Append(header, uint32_t{0});
        const uint32_t checksum = Checksum(header);
        std::memcpy(&header[0x14], &checksum, sizeof checksum);
        Write(table);
        m_file.seekp(0);
        m_file.write(header.data(), static_cast<std::streamsize>(header.size()));
        m_file.close();
        if (!m_file)
            throw S_Stop{m_path.string() + " could not be written"};
        return m_size;
    }

private:
    static S_Stop TooLarge()
    {
        return S_Stop{"the archive would have more than 2 GB, which the game cannot read: make two mods of it, or leave it a folder"};
    }
    void Write(const std::string &data)
    {
        if (m_size + data.size() + (m_entries.size() + 1) * TABLE_ENTRY > LARGEST_ARCHIVE)
            throw TooLarge();
        m_file.write(data.data(), static_cast<std::streamsize>(data.size()));
        if (!m_file)
            throw S_Stop{m_path.string() + " could not be written"};
        m_size += data.size();
    }

    fs::path m_path;
    std::ofstream m_file;
    bool m_compress;
    C_Compressor m_compressor;
    std::vector<S_Packed> m_entries;
    uint64_t m_size = 0;
};

std::string SizeText(uint64_t size)
{
    char text[32];
    if (size < 1024 * 1024)
        std::snprintf(text, sizeof text, "%.0f KB", static_cast<double>(size) / 1024 + 0.5);
    else
        std::snprintf(text, sizeof text, "%.1f MB", static_cast<double>(size) / (1024 * 1024));
    return text;
}

bool IsId(const std::string &id)
{
    return !id.empty() && id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-.") == std::string::npos;
}

}  // namespace

int Pack(const S_Options &options)
{
    if (options.words.empty() || options.words.size() > 2)
        throw S_Stop{"pack what? A mod's folder, and the archive's name if it is to have another: hd2mod pack MyMod"};
    if (!options.compression.empty() && options.compression != "lzss" && options.compression != "none")
        throw S_Stop{"--compression is lzss or none"};
    FindGame(options.game);
    const fs::path folder = FindMod(options.words[0]);
    std::error_code error;
    if (!fs::is_directory(folder, error))
        throw S_Stop{folder.string() + " is not a folder"};
    fs::path archive = options.words.size() == 2 ? Absolute(options.words[1]) : fs::path(folder.string() + ".dta");
    if (!SameName(archive.extension().string(), ".dta"))
        throw S_Stop{archive.string() + ": the game takes only names that end in .dta"};
    if (options.words.size() == 2 && !options.force && fs::exists(archive, error))
        throw S_Stop{archive.string() + " is there already: --force writes over it"};

    std::vector<S_PackFile> files;
    Problems problems;
    AddFolder(files, folder, "", archive, problems);
    for (const std::string &problem : problems)
        Say("%s\n", problem.c_str());
    if (!problems.empty())
        throw S_Stop{"nothing was packed"};
    if (files.empty())
        throw S_Stop{folder.string() + " has no files"};

    // (Written beside it first: the archive that is there stays whole until the new one is.)
    const fs::path part = archive.string() + ".part";
    uint64_t size = 0;
    try {
        C_ArchiveWriter writer(part, options.compression != "none");
        for (const S_PackFile &file : files)
            writer.Add(file);
        size = writer.Finish();
    } catch (...) {
        fs::remove(part, error);
        throw;
    }
    fs::rename(part, archive, error);
    if (error) {
        const std::string why = error.message();
        fs::remove(part, error);
        throw S_Stop{archive.string() + " could not be written (is the game running?): " + why};
    }
    Say("%s: %zu files, %s\n", archive.string().c_str(), files.size(), SizeText(size).c_str());

    if (FindInside(folder, "mod.toml").empty())
        Say("It has no mod.toml, which says its name and version (docs/Mods.md).\n");
    std::string whole;
    for (const S_Converter &converter : Converters()) {
        for (const std::string &place : PlacesOf(converter)) {
            if (!FindInside(folder, place).empty())
                whole += (whole.empty() ? "" : ", ") + place;
        }
    }
    if (!whole.empty())
        Say("It has whole tables, which take the place of every other mod's: %s. hd2mod convert makes small files of them.\n", whole.c_str());
    if (SameName(archive.parent_path().string(), folder.parent_path().string()) && SameName(folder.parent_path().string(), ModsFolder().string()))
        Say("The game uses the folder while it is in Mods beside the archive.\n");
    return 0;
}

int NewMod(const S_Options &options)
{
    if (options.words.size() != 1)
        throw S_Stop{"which name? hd2mod new MyMod"};
    const std::string &word = options.words[0];
    // (A name alone: into the game's Mods folder.)
    const bool isName = word.find_first_of("\\/") == std::string::npos && word != "." && word != "..";
    const fs::path folder = isName && FindGame(options.game) ? ModsFolder() / word : Absolute(word);
    const std::string name = folder.filename().string();
    std::string id = options.id;
    if (id.empty()) {
        for (const char c : LowerName(name))
            id += IsId(std::string(1, c)) ? c : '_';
    }
    if (!IsId(id))
        throw S_Stop{"--id: a mod's id has only small letters, digits, _, - and ."};
    std::error_code error;
    if (fs::exists(folder, error))
        throw S_Stop{folder.string() + " is there already"};
    const std::string shown = Quoted(Utf8(options.name.empty() ? name : options.name));
    std::string text = "# What the mod says of itself (docs/Mods.md, \"mod.toml\").\n"
                       "id = " + Quoted(id) + "\n"
                       "name = " + shown + "\n"
                       "version = \"1.0\"\n"
                       "#author = \"\"\n"
                       "#description = \"\"\n"
                       "#needs_openhd2 = \"" + version_text::OwnVersion() + "\"       # the lowest version of the game that it works with\n"
                       "#needs = [\"another_mod\"]     # mods that have to be there too, by their ids\n"
                       "#above = [\"another_mod\"]     # mods that have to be lower, if they are there\n"
                       "#conflicts = [\"another_mod\"] # mods that it does not work with\n";
    WriteDiskFile(folder / "mod.toml", text);
    fs::create_directories(folder / "Tables" / "OpenHD2", error);
    if (error)
        throw S_Stop{folder.string() + " could not be made: " + error.message()};
    Say("%s\n", folder.string().c_str());
    Say("Its values go into Tables\\OpenHD2, as items.toml (docs/Data_Tables.md), and its files into Models, Maps, Sounds and so on.\n");
    Say("A new entry has a name that begins with the id: [items.\"%s:my_rifle\"]\n", id.c_str());
    return 0;
}
