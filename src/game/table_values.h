// (Port) Kinds of values of the port's tables (table_fields.h).
#pragma once

// From one number to another, by chance: in the file as [1, 2]. The original's code has the least and what chance adds to
// it, and so has this, for the same results.
struct S_Span {
    float least = 0.0f;
    float more = 0.0f;
};

// The smallest and the largest whole number that something can be set to: in the file as [1, 2].
struct S_Limits {
    int least = 0;
    int most = 0;

    int Keep(int value) const { return value < least ? least : value > most ? most : value; }
};
