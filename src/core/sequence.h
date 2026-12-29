#ifndef SEQUENCE_H
#define SEQUENCE_H
#include <stdint.h>
#include <stddef.h>
enum { SLOTS=8, STEPS=8, SEQ=1, FX, ENV, LFO, WORLD, ROAM };
enum { CURSOR, SLOT, LENGTH, VALUE, PLAY, ATTACK, TUNING, VOICE, RING, RANGE, PACE, FORCE };
typedef struct { uint8_t range, pace, force; } Motion;
typedef struct { uint8_t voice, ring; } Tone;
typedef struct {
    uint8_t stone[STEPS], length, grit, decay, depth;
} Pattern;
typedef struct {
    uint8_t format, slot, tool[MAX_WORKERS];
    Pattern patterns[SLOTS];
    uint8_t xp[MAX_WORKERS], biome, hall;
    uint8_t attack[SLOTS], stone_tune;
    Motion motion[MAX_WORKERS];
    Tone tone[SLOTS];
} Bank;
#define V3_SIZE offsetof(Bank,motion)
#define V2_SIZE offsetof(Bank,attack)
#define LEGACY_SIZE offsetof(Bank,xp)
typedef struct {
    Pattern pattern;
    uint8_t enabled, revision, biome, hall, attack, stone_tune;
    Motion motion[MAX_WORKERS];
    Tone tone;
} Patch;
typedef struct {
    Patch patch;
    uint8_t page, slot, cursor, playing, desktop, miner;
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
