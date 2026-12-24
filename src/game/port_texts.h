// (Port) The port's own menu texts (24000-24999) in the game's other languages, the code pages its texts are in
// (Windows-1252; Czech 1250). English is in the code that shows them. A text file of the language's Text folder
// with the same id wins (the game loads every .txt there). Machine translations: to change one, edit its line
// here (octal escapes: the code page's bytes) or put the id in that file.
#pragma once

#include <cstring>

namespace port_texts {

struct S_Text {
    int id;
    const char *texts[5];   // german, french, italian, spanish, czech
};

inline const char *const kLanguages[] = {"german", "french", "italian", "spanish", "czech"};

inline const S_Text kTexts[] = {
    {24000, {"ANZEIGE-EINSTELLUNGEN", "OPTIONS D'AFFICHAGE", "IMPOSTAZIONI SCHERMO", "CONFIGURACI\323N DE PANTALLA", "NASTAVEN\315 OBRAZOVKY"}},
    {24001, {"Anzeige-Optionen:  (R) = Neustart n\366tig", "Options d'affichage :  (R) = red\351marrage requis", "Opzioni schermo:  (R) = riavvio richiesto", "Opciones de pantalla:  (R) = requiere reiniciar", "Nastaven\355 obrazovky:  (R) = vy\236aduje restart"}},
    {24002, {"SICHTFELD", "CHAMP DE VISION", "CAMPO VISIVO", "CAMPO DE VISI\323N", "ZORN\311 POLE"}},
    {24003, {"SICHTFELD DER WAFFE", "CHAMP DE VISION ARME", "CAMPO VISIVO ARMA", "CAMPO DE VISI\323N ARMA", "ZORN\311 POLE ZBRAN\314"}},
    {24004, {"ORIGINAL-ZOOM DER VISIERE", "ZOOM D'ORIGINE DES VISEURS", "ZOOM ORIGINALE MIRINI", "ZOOM ORIGINAL DE MIRAS", "P\331VODN\315 P\330IBL\315\216EN\315 MI\330IDEL"}},
    {24005, {"ZWISCHENSEQUENZEN F\334LLEN", "CINEMATIQUES PLEIN ECRAN", "FILMATI A TUTTO SCHERMO", "ESCENAS A PANTALLA COMPLETA", "ANIMACE P\330ES CELOU OBRAZOVKU"}},
    {24006, {"GRAFIK-EINSTELLUNGEN", "OPTIONS GRAPHIQUES", "IMPOSTAZIONI GRAFICA", "CONFIGURACI\323N GR\301FICA", "NASTAVEN\315 GRAFIKY"}},
    {24007, {"Grafik-Optionen:  (R) = Neustart n\366tig", "Options graphiques :  (R) = red\351marrage requis", "Opzioni grafica:  (R) = riavvio richiesto", "Opciones gr\341ficas:  (R) = requiere reiniciar", "Nastaven\355 grafiky:  (R) = vy\236aduje restart"}},
    {24009, {"AUS", "NON", "NO", "NO", "VYP"}},
    {24020, {"FAHRZEUG-BELEUCHTUNG", "ECLAIRAGE DES VEHICULES", "ILLUMINAZIONE VEICOLI", "ILUMINACI\323N DE VEH\315CULOS", "OSV\314TLEN\315 VOZIDEL"}},
    {24021, {"SOLDATEN-BELEUCHTUNG", "ECLAIRAGE DES SOLDATS", "ILLUMINAZIONE SOLDATI", "ILUMINACI\323N DE SOLDADOS", "OSV\314TLEN\315 VOJ\301K\331"}},
    {24022, {"SCHATTEN SITZENDER SOLDATEN", "OMBRES DES SOLDATS ASSIS", "OMBRE SOLDATI SEDUTI", "SOMBRAS DE SOLDADOS SENTADOS", "ST\315NY SED\315C\315CH VOJ\301K\331"}},
    {24023, {"ANISOTROPE FILTERUNG", "FILTRAGE ANISOTROPE", "FILTRO ANISOTROPICO", "FILTRADO ANISOTR\323PICO", "ANIZOTROPN\315 FILTROV\301N\315"}},
    {24024, {"BESSERE MIPMAPS", "MIPMAPS AMELIORES", "MIPMAP MIGLIORATE", "MIPMAPS MEJORADOS", "LEP\212\315 MIPMAPY"}},
    {24025, {"COLOR-KEY-MIPMAPS", "MIPMAPS COULEUR CLE", "MIPMAP COLOR KEY", "MIPMAPS DE COLOR CLAVE", "MIPMAPY S BAREVN\335M KL\315\310EM"}},
    {24026, {"KANTENGL\304TTUNG", "ANTICRENELAGE", "ANTIALIASING", "ANTIALIASING", "VYHLAZOV\301N\315 HRAN"}},
    {24027, {"ALPHA TO COVERAGE", "ALPHA TO COVERAGE", "ALPHA TO COVERAGE", "ALPHA TO COVERAGE", "ALPHA TO COVERAGE"}},
    {24028, {"UMGEBUNGSVERDECKUNG", "OCCLUSION AMBIANTE", "OCCLUSIONE AMBIENTALE", "OCLUSI\323N AMBIENTAL", "OKOLN\315 ZAST\315N\314N\315"}},
    {24029, {"VERDECKUNG ST\304RKE %", "FORCE OCCLUSION %", "INTENSIT\300 OCCLUSIONE %", "INTENSIDAD OCLUSI\323N %", "S\315LA ZAST\315N\314N\315 %"}},
    {24030, {"WEICHE LIGHTMAPS", "LIGHTMAPS LISSES", "LIGHTMAP MORBIDE", "LIGHTMAPS SUAVES", "HLADK\311 LIGHTMAPY"}},
    {24031, {"WEICHE PARTIKEL", "PARTICULES DOUCES", "PARTICELLE MORBIDE", "PART\315CULAS SUAVES", "M\314KK\311 \310\301STICE"}},
    {24032, {"PRO-PIXEL-BELEUCHTUNG", "ECLAIRAGE PAR PIXEL", "ILLUMINAZIONE PER PIXEL", "ILUMINACI\323N POR P\315XEL", "OSV\314TLEN\315 PO PIXELECH"}},
    {24033, {"SONNENSCHATTEN", "OMBRES DU SOLEIL", "OMBRE DEL SOLE", "SOMBRAS DEL SOL", "ST\315NY OD SLUNCE"}},
    {24034, {"DETAILLIERTE SCHATTEN", "OMBRES DETAILLEES", "OMBRE DETTAGLIATE", "SOMBRAS DETALLADAS", "DETAILN\315 ST\315NY"}},
    {24035, {"WASSERSPIEGELUNGEN", "REFLETS DANS L'EAU", "RIFLESSI DELL'ACQUA", "REFLEJOS EN EL AGUA", "ODRAZY NA VOD\314"}},
    {24036, {"SPIEGELUNGEN %", "REFLETS %", "RIFLESSI %", "REFLEJOS %", "ODRAZY %"}},
    {24037, {"WEICHE UFERLINIEN", "RIVAGES ADOUCIS", "RIVE MORBIDE", "ORILLAS SUAVES", "M\314KK\311 B\330EHY"}},
    {24038, {"BEWEGTES WASSER", "EAU EN MOUVEMENT", "ACQUA IN MOVIMENTO", "AGUA EN MOVIMIENTO", "POHYBLIV\301 VODA"}},
    {24039, {"SONNENGLITZERN AUF WASSER", "SOLEIL SUR L'EAU", "RIVERBERO DEL SOLE", "BRILLO DEL SOL EN EL AGUA", "T\330PYT SLUNCE NA VOD\314"}},
    {24040, {"FL\334SSIGE WASSERANIMATION", "ANIMATION FLUIDE DE L'EAU", "ANIMAZIONE FLUIDA ACQUA", "ANIMACI\323N SUAVE DEL AGUA", "PLYNUL\301 ANIMACE VODY"}},
    {24041, {"WEICHE DETAILSTUFEN", "TRANSITIONS DE DETAIL", "TRANSIZIONI DETTAGLIO", "TRANSICIONES DE DETALLE", "PLYNUL\311 \332ROVN\314 DETAILU"}},
    {24042, {"RENDER-SKALIERUNG %", "ECHELLE DE RENDU %", "SCALA DI RENDERING %", "ESCALA DE RENDERIZADO %", "M\314\330\315TKO VYKRESLOV\301N\315 %"}},
    {24043, {"SCH\304RFUNG %", "NETTETE %", "NITIDEZZA %", "NITIDEZ %", "ZOST\330EN\315 %"}},
    {24044, {"BLOOM", "BLOOM", "BLOOM", "BLOOM", "BLOOM"}},
    {24045, {"BLOOM-ST\304RKE %", "FORCE DU BLOOM %", "INTENSIT\300 BLOOM %", "INTENSIDAD BLOOM %", "S\315LA BLOOMU %"}},
    {24046, {"TONKURVE", "COURBE DE TONS", "CURVA TONALE", "CURVA DE TONOS", "T\323NOV\301 K\330IVKA"}},
    {24047, {"TONKURVE %", "COURBE DE TONS %", "CURVA TONALE %", "CURVA DE TONOS %", "T\323NOV\301 K\330IVKA %"}},
    {24050, {"RENDERER", "RENDU", "RENDERER", "RENDERIZADOR", "VYKRESLOV\301N\315"}},
    {24051, {"AUFL\326SUNG", "RESOLUTION", "RISOLUZIONE", "RESOLUCI\323N", "ROZLI\212EN\315"}},
    {24052, {"FENSTERMODUS", "MODE D'AFFICHAGE", "MODALIT\300 FINESTRA", "MODO DE VENTANA", "RE\216IM OKNA"}},
    {24053, {"BREITBILD", "ECRAN LARGE", "WIDESCREEN", "PANOR\301MICO", "\212IROKO\332HL\335"}},
    {24054, {"AUF BILDSCHIRM STRECKEN", "ETIRER A L'ECRAN", "ADATTA ALLO SCHERMO", "ESTIRAR A LA PANTALLA", "ROZT\301HNOUT NA OBRAZOVKU"}},
    {24055, {"VSYNC", "VSYNC", "VSYNC", "VSYNC", "VSYNC"}},
    {24056, {"NIEDRIGE LATENZ", "FAIBLE LATENCE", "BASSA LATENZA", "BAJA LATENCIA", "N\315ZK\301 LATENCE"}},
    {24057, {"MINIMIEREN BEI ALT-TAB", "REDUIRE AVEC ALT-TAB", "RIDUCI CON ALT-TAB", "MINIMIZAR CON ALT-TAB", "MINIMALIZOVAT P\330I ALT-TAB"}},
    {24058, {"PAUSE IM HINTERGRUND", "PAUSE EN ARRIERE-PLAN", "PAUSA IN BACKGROUND", "PAUSA EN SEGUNDO PLANO", "PAUZA NA POZAD\315"}},
    {24059, {"GAMMA-KORREKTUR", "CORRECTION GAMMA", "CORREZIONE GAMMA", "CORRECCI\323N GAMMA", "KOREKCE GAMA"}},
    {24060, {"FENSTER", "FENETRE", "FINESTRA", "VENTANA", "OKNO"}},
    {24061, {"VOLLBILD", "PLEIN ECRAN", "SCHERMO INTERO", "PANTALLA COMPLETA", "CEL\301 OBRAZOVKA"}},
    {24062, {"4:3-MEN\334S", "MENUS 4:3", "MENU 4:3", "MEN\332S 4:3", "MENU 4:3"}},
    {24063, {"MEN\334S STRECKEN", "MENUS ETIRES", "MENU ADATTATI", "MEN\332S ESTIRADOS", "ROZTA\216EN\301 MENU"}},
    {24064, {"4:3 MIT BALKEN", "4:3 AVEC BANDES", "4:3 CON BANDE", "4:3 CON BARRAS", "4:3 S PRUHY"}},
    {24065, {"4:3 GESTRECKT", "4:3 ETIRE", "4:3 ADATTATO", "4:3 ESTIRADO", "4:3 ROZTA\216EN\311"}},
    {24066, {"AN", "OUI", "S\314", "S\315", "ZAP"}},
    {24067, {"SCHNELL (MAILBOX)", "RAPIDE (MAILBOX)", "VELOCE (MAILBOX)", "R\301PIDO (MAILBOX)", "RYCHL\311 (MAILBOX)"}},
    {24068, {"Einige \304nderungen wirken erst nach einem Neustart. Jetzt neu starten?", "Certains changements demandent un red\351marrage. Red\351marrer maintenant ?", "Alcune modifiche richiedono il riavvio. Riavviare ora?", "Algunos cambios requieren reiniciar el juego. \277Reiniciar ahora?", "N\354kter\351 zm\354ny se projev\355 a\236 po restartu hry. Restartovat nyn\355?"}},
    {24069, {"SOUND AUS", "SON COUPE", "AUDIO DISATTIVATO", "SONIDO DESACTIVADO", "VYPNOUT ZVUK"}},
    {24071, {"EMPFINDLICHKEIT FEIN %", "ECHELLE SENSIBILITE %", "SCALA SENSIBILIT\300 %", "ESCALA DE SENSIBILIDAD %", "M\314\330\315TKO CITLIVOSTI %"}},
    {24072, {"VOLLE SCHNELLE DREHUNGEN", "ROTATIONS RAPIDES ENTIERES", "ROTAZIONI RAPIDE COMPLETE", "GIROS R\301PIDOS COMPLETOS", "PLN\311 RYCHL\311 OTO\310KY"}},
    {24073, {"MAUSTEMPO FOLGT ZOOM", "SOURIS SELON LE ZOOM", "MOUSE SEGUE LO ZOOM", "RAT\323N SEG\332N EL ZOOM", "RYCHLOST MY\212I PODLE ZOOMU"}},
    {24074, {"SIMULATIONS-KORREKTUREN", "CORRECTIFS DE SIMULATION", "CORREZIONI SIMULAZIONE", "CORRECCIONES DE SIMULACI\323N", "OPRAVY SIMULACE"}},
    {24075, {"SPRACHE", "LANGUE", "LINGUA", "IDIOMA", "JAZYK"}},
    {24076, {"MONITOR", "MONITEUR", "MONITOR", "MONITOR", "MONITOR"}},
    {24077, {"TRILINEARE FILTERUNG", "FILTRAGE TRILINEAIRE", "FILTRO TRILINEARE", "FILTRADO TRILINEAL", "TRILINE\301RN\315 FILTROV\301N\315"}},
    {24078, {"32-BIT-BILDTEXTUREN", "TEXTURES IMAGE 32 BITS", "TEXTURE IMMAGINE 32 BIT", "TEXTURAS DE IMAGEN 32 BITS", "32BITOV\311 OBRAZOV\311 TEXTURY"}},
    {24079, {"32-BIT-LIGHTMAPS", "LIGHTMAPS 32 BITS", "LIGHTMAP 32 BIT", "LIGHTMAPS DE 32 BITS", "32BITOV\311 LIGHTMAPY"}},
    {24080, {"PORTAL-REICHWEITE CM", "PORTEE PORTAIL CM", "PORTATA PORTALE CM", "ALCANCE DE PORTAL CM", "DOSAH PORT\301LU CM"}},
    {24081, {"OPENGL-PUFFER-STREAMING", "STREAMING TAMPONS OPENGL", "STREAMING BUFFER OPENGL", "STREAMING DE B\332FERES OPENGL", "STREAMOV\301N\315 BUFFER\331 OPENGL"}},
    {24082, {"VERDECKUNGSRADIUS CM", "RAYON OCCLUSION CM", "RAGGIO OCCLUSIONE CM", "RADIO DE OCLUSI\323N CM", "POLOM\314R ZAST\315N\314N\315 CM"}},
    {24083, {"PARTIKEL-\334BERGANG CM", "FONDU PARTICULES CM", "SFUMATURA PARTICELLE CM", "FUNDIDO DE PART\315CULAS CM", "P\330ECHOD \310\301STIC CM"}},
    {24084, {"UFER-\334BERGANG CM", "FONDU RIVAGE CM", "SFUMATURA RIVA CM", "FUNDIDO DE ORILLA CM", "P\330ECHOD B\330EHU CM"}},
    {24085, {"DETAIL-\334BERGANG MS", "DUREE FONDU DETAIL MS", "DURATA SFUMATURA MS", "TIEMPO DE TRANSICI\323N MS", "DOBA P\330ECHODU DETAILU MS"}},
    {24086, {"BLOOM-SCHWELLE %", "SEUIL DU BLOOM %", "SOGLIA BLOOM %", "UMBRAL DE BLOOM %", "PR\301H BLOOMU %"}},
    {24087, {"32-BIT-TEXTUREN", "TEXTURES 32 BITS", "TEXTURE A 32 BIT", "TEXTURAS DE 32 BITS", "32BITOV\311 TEXTURY"}},
    {24088, {"TEXTUREN HALBE GR\326SSE", "TEXTURES DEMI-TAILLE", "TEXTURE A MET\300", "TEXTURAS A MITAD", "TEXTURY POLOVI\310N\315 VELIKOSTI"}},
    {24089, {"KOMPRIMIERTE TEXTUREN", "TEXTURES COMPRESSEES", "TEXTURE COMPRESSE", "TEXTURAS COMPRIMIDAS", "KOMPRIMOVAN\311 TEXTURY"}},
    {24090, {"Erweitert:", "Avanc\351 :", "Avanzate:", "Avanzado:", "Pokro\350il\351:"}},
    {24091, {"NEIGUNG BEIM ZIELEN", "INCLINAISON EN VISEE", "INCLINAZIONE IN MIRA", "INCLINACI\323N AL APUNTAR", "N\301KLON P\330I M\315\330EN\315"}},
    {24092, {"W\304NDE D\304MPFEN GER\304USCHE", "MURS ETOUFFENT LES SONS", "I MURI ATTUTISCONO I SUONI", "LOS MUROS AMORTIGUAN SONIDOS", "ZDI TLUM\315 ZVUKY"}},
    {24093, {"RAUMHALL", "ECHO DES PIECES", "RIVERBERO STANZE", "ECO DE SALAS", "OZV\314NA M\315STNOST\315"}},
    {24094, {"FEHLENDE ERG\304NZEN", "AJOUTER SI ABSENT", "AGGIUNGI MANCANTI", "A\321ADIR SI FALTA", "DOPLNIT CHYB\314J\315C\315"}},
    {24095, {"ALLE ERSETZEN", "TOUT REMPLACER", "SOSTITUISCI TUTTI", "REEMPLAZAR TODO", "NAHRADIT V\212E"}},
    {24096, {"LAUTLOSER MESSERANGRIFF", "ELIMINATIONS AU COUTEAU", "UCCISIONI COL COLTELLO", "MUERTES CON CUCHILLO", "TICH\311 ZABIT\315 NO\216EM"}},
    {24097, {"MESSERANGRIFF ANZEIGEN", "INDICATION DU COUTEAU", "INDICAZIONE COLTELLO", "AVISO DEL CUCHILLO", "N\301POV\314DA K NO\216I"}},
    {24098, {"LEICHEN TRAGEN IM KOOP", "PORTER LES CORPS EN COOP", "PORTARE CORPI IN COOP", "LLEVAR CUERPOS EN COOP", "NO\212EN\315 T\314L V KOOPERACI"}},
    {24099, {"VERKLEIDUNG IM KOOP", "DEGUISEMENT EN COOP", "TRAVESTIMENTO IN COOP", "DISFRAZ EN COOP", "P\330EVLEKY V KOOPERACI"}},
    {24100, {"Die Kampagne dieses Spielstands ist nicht installiert.", "La campagne de cette sauvegarde n'est pas install\351e.", "La campagna di questo salvataggio non \350 installata.", "La campa\361a de esta partida guardada no est\341 instalada.", "Kampa\362 t\351to ulo\236en\351 hry nen\355 nainstalov\341na."}},
    {24101, {"EIGENE KAMPAGNEN", "CAMPAGNES PERSONNALISEES", "CAMPAGNE PERSONALIZZATE", "CAMPA\321AS PERSONALIZADAS", "VLASTN\315 KAMPAN\314"}},
    {24102, {"EIGENE MISSIONEN", "MISSIONS PERSONNALISEES", "MISSIONI PERSONALIZZATE", "MISIONES PERSONALIZADAS", "VLASTN\315 MISE"}},
    {24103, {"EIGENE KAMPAGNEN: Kampagnen anderer Autoren, jede in einem eigenen Ordner in \"Campaigns\" im Ordner des Spiels.", "CAMPAGNES PERSONNALISEES : des campagnes d'autres auteurs, chacune dans son dossier dans \"Campaigns\", dans le dossier du jeu.", "CAMPAGNE PERSONALIZZATE: campagne di altri autori, ognuna in una cartella propria in \"Campaigns\", nella cartella del gioco.", "CAMPA\321AS PERSONALIZADAS: campa\361as de otros autores, cada una en su carpeta dentro de \"Campaigns\", en la carpeta del juego.", "VLASTN\315 KAMPAN\314: kampan\354 jin\375ch autor\371, ka\236d\341 ve sv\351 slo\236ce v \"Campaigns\" ve slo\236ce hry."}},
    {24104, {"EIGENE MISSIONEN: einzelne Missionen anderer Autoren und die Missionen eigener Kampagnen, die Sie abgeschlossen haben.", "MISSIONS PERSONNALISEES : les missions seules d'autres auteurs, et celles des campagnes personnalis\351es que vous avez termin\351es.", "MISSIONI PERSONALIZZATE: missioni singole di altri autori e quelle delle campagne personalizzate che avete completato.", "MISIONES PERSONALIZADAS: misiones sueltas de otros autores y las de las campa\361as personalizadas que ha completado.", "VLASTN\315 MISE: samostatn\351 mise jin\375ch autor\371 a dokon\350en\351 mise vlastn\355ch kampan\355."}},
    {24105, {"Es sind keine eigenen Kampagnen installiert. Kopieren Sie den Ordner einer Kampagne nach \"Campaigns\" im Ordner des Spiels und starten Sie das Spiel neu. Was geladen wurde und was nicht, steht in Campaigns\\campaigns.log.", "Aucune campagne personnalis\351e n'est install\351e. Copiez le dossier d'une campagne dans \"Campaigns\", dans le dossier du jeu, puis relancez le jeu. Campaigns\\campaigns.log indique ce qui a \351t\351 charg\351 ou non.", "Nessuna campagna personalizzata installata. Copiate la cartella di una campagna in \"Campaigns\", nella cartella del gioco, e riavviate il gioco. Campaigns\\campaigns.log dice che cosa \350 stato caricato e che cosa no.", "No hay campa\361as personalizadas instaladas. Copie la carpeta de una campa\361a en \"Campaigns\", en la carpeta del juego, y reinicie el juego. Campaigns\\campaigns.log indica qu\351 se ha cargado y qu\351 no.", "\216\341dn\351 vlastn\355 kampan\354 nejsou nainstalov\341ny. Zkop\355rujte slo\236ku kampan\354 do \"Campaigns\" ve slo\236ce hry a spus\235te hru znovu. Co se na\350etlo a co ne, je v Campaigns\\campaigns.log."}},
    {24106, {"Es sind keine eigenen Missionen verf\374gbar. Kopieren Sie ihren Ordner nach \"Campaigns\" im Ordner des Spiels und starten Sie das Spiel neu. Die Missionen einer eigenen Kampagne erscheinen hier, sobald sie abgeschlossen sind.", "Aucune mission personnalis\351e n'est disponible. Copiez leur dossier dans \"Campaigns\", dans le dossier du jeu, puis relancez le jeu. Les missions d'une campagne personnalis\351e apparaissent ici une fois termin\351es.", "Nessuna missione personalizzata disponibile. Copiate la loro cartella in \"Campaigns\", nella cartella del gioco, e riavviate il gioco. Le missioni di una campagna personalizzata appaiono qui una volta completate.", "No hay misiones personalizadas disponibles. Copie su carpeta en \"Campaigns\", en la carpeta del juego, y reinicie el juego. Las misiones de una campa\361a personalizada aparecen aqu\355 al completarlas.", "\216\341dn\351 vlastn\355 mise nejsou k dispozici. Zkop\355rujte jejich slo\236ku do \"Campaigns\" ve slo\236ce hry a spus\235te hru znovu. Mise vlastn\355 kampan\354 se zde objev\355 po dokon\350en\355."}},
    {24107, {"Liste der Kampagnen:", "Liste des campagnes :", "Elenco delle campagne:", "Lista de campa\361as:", "Seznam kampan\355:"}},
    {24108, {"INTROFILME \334BERSPRINGEN", "PASSER LES FILMS D'INTRO", "SALTA FILMATI INIZIALI", "OMITIR PEL\315CULAS INICIALES", "P\330ESKO\310IT \332VODN\315 FILMY"}},
    {24109, {"KOMPASS IM MEHRSPIELER", "BOUSSOLE EN MULTIJOUEUR", "BUSSOLA IN MULTIGIOCATORE", "BR\332JULA EN MULTIJUGADOR", "KOMPAS VE H\330E V\315CE HR\301\310\331"}},
    {24110, {"BILDRATENLIMIT", "LIMITE D'IMAGES/S", "LIMITE FPS", "L\315MITE DE FPS", "LIMIT SN\315MK\331/S"}},
    {24111, {"HUD UNVERZERRT", "ATH SANS D\311FORMATION", "HUD NON DEFORMATO", "HUD SIN DEFORMAR", "HUD BEZ ROZTA\216EN\315"}},
    {24112, {"HUD-GR\326SSE %", "TAILLE DE L'ATH %", "DIMENSIONE HUD %", "TAMA\321O DEL HUD %", "VELIKOST HUD %"}},
};

// The text of `id` in the game's language `language` (a folder of Text: case ignored); none: nullptr.
inline const char *Find(int id, const char *language)
{
    int column = -1;
    for (int i = 0; i < static_cast<int>(sizeof kLanguages / sizeof *kLanguages); ++i) {
        const char *a = kLanguages[i], *b = language;
        while (*a && *b && (*a | 0x20) == (*b | 0x20))
            ++a, ++b;
        if (!*a && !*b)
            column = i;
    }
    if (column < 0)
        return nullptr;
    for (const S_Text &text : kTexts) {
        if (text.id == id)
            return text.texts[column];
    }
    return nullptr;
}

} // namespace port_texts
