#ifndef SEQUENCE_H
#define SEQUENCE_H
#include <stdint.h>
enum { SLOTS=8, STEPS=8, SEQ=1, FX, ENV, LFO };
enum { CURSOR, SLOT, LENGTH, VALUE, PLAY };
typedef struct {
    uint8_t stone[STEPS], length, grit, decay, depth;
} Pattern;
typedef struct {
    uint8_t format, slot, tool[MAX_WORKERS];
    Pattern patterns[SLOTS];
} Bank;
typedef struct {
    Pattern pattern;
    uint8_t enabled, revision;
} Patch;
typedef struct {
    Patch patch;
    uint8_t page, slot, cursor, playing, desktop;
    int8_t saved;
} Panel;
typedef struct {
    Panel panel;
    Bank bank;
} Editor;
typedef struct {
    Patch patch;
    uint8_t next, phase, last;
} Sequence;
void open_bank(Editor *ed,int loaded);
void edit_pattern(Editor *ed,int control,int delta);
void sync_patch(Sequence *seq,Patch patch);
int sequence_stone(const Sequence *seq,int fallback,int backwards);
int sequence_hit(Sequence *seq,int fallback,int backwards);
int accent(const Sequence *seq);
#endif
