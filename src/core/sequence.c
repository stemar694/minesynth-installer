#include "mine.h"

static int valid(const Bank *b)
{
    if (b->format!=4 || b->stone_tune>1 || b->slot>=SLOTS || b->biome>=BIOMES || b->hall>8) return 0;
    for (int i=0;i<MAX_WORKERS;i++) if (b->xp[i]>MAX_XP || b->tool[i]>=3+level(b->xp[i])) return 0;
    for (int i=0;i<SLOTS;i++) {
        const Pattern *p=&b->patterns[i];
        if (b->tone[i].voice>4 || b->tone[i].ring>8) return 0;
        if (b->attack[i]>250 || !p->length || p->length>STEPS || p->grit>8 || p->decay>8 || p->depth>8) return 0;
        for (int j=0;j<STEPS;j++) if (p->stone[j]>=STONES) return 0;
    }
    for (int i=0;i<MAX_WORKERS;i++) {
        Motion m=b->motion[i];
        if (m.range>8 || m.pace>8 || m.force>8) return 0;
    }
    return 1;
}

static void new_controls(Bank *b)
{
    b->format=4;
    for (int i=0;i<MAX_WORKERS;i++) b->motion[i]=(Motion){6,3,5};
    for (int i=0;i<SLOTS;i++) b->tone[i]=(Tone){0,4};
}

void open_bank(Editor *ed,int loaded)
{
    if (loaded && ed->bank.format==1) {
        ed->bank.format=2;
        for (int i=0;i<MAX_WORKERS;i++) ed->bank.xp[i]=0;
        ed->bank.biome=0;
        ed->bank.hall=2;
    }
    if (loaded && ed->bank.format==2) {
        ed->bank.format=3;
        ed->bank.stone_tune=0;
        for (int i=0;i<SLOTS;i++) ed->bank.attack[i]=0;
    }
    if (loaded && ed->bank.format==3) new_controls(&ed->bank);
    if (!loaded || !valid(&ed->bank)) {
        ed->bank=(Bank){.hall=2};
        new_controls(&ed->bank);
        for (int i=0;i<SLOTS;i++) {
            Pattern *p=&ed->bank.patterns[i];
            p->length=STEPS;
            p->grit=p->decay=4;
            for (int j=0;j<STEPS;j++) p->stone[j]=(i*4+j)%STONES;
        }
    }
    ed->panel=(Panel){.slot=ed->bank.slot};
    for (int i=0;i<MAX_WORKERS;i++) ed->panel.patch.motion[i]=ed->bank.motion[i];
    ed->panel.patch.tone=ed->bank.tone[ed->bank.slot];
    ed->panel.patch.attack=ed->bank.attack[ed->bank.slot];
    ed->panel.patch.stone_tune=ed->bank.stone_tune;
    ed->panel.patch.biome=ed->bank.biome;
    ed->panel.patch.hall=ed->bank.hall;
    ed->panel.patch.pattern=ed->bank.patterns[ed->bank.slot];
}

static int adjust(int value,int delta,int min,int max)
{
    return delta>max-value ? max : delta<min-value ? min : value+delta;
}

void edit_pattern(Editor *ed,int control,int delta)
{
    Panel *u=&ed->panel;
    Pattern *p=&u->patch.pattern;
    if (control==PLAY) {
        u->patch.enabled=!u->patch.enabled;
        u->patch.revision++;
        return;
    }
    if (u->page==ROAM) {
        if (control==CURSOR) {
            u->miner=(u->miner+MAX_WORKERS+delta%MAX_WORKERS)%MAX_WORKERS;
            return;
        }
        Motion *m=&u->patch.motion[u->miner];
        if (control==RANGE) m->range=adjust(m->range,delta,0,8);
        if (control==PACE) m->pace=adjust(m->pace,delta,0,8);
        if (control==FORCE) m->force=adjust(m->force,delta,0,8);
        ed->bank.motion[u->miner]=*m;
        u->saved=0;
        return;
    }
    if (control==VOICE || control==RING) {
        Tone *t=&u->patch.tone;
        if (control==VOICE) t->voice=adjust(t->voice,delta,0,4);
        else t->ring=adjust(t->ring,delta,0,8);
        ed->bank.tone[u->slot]=*t;
        u->saved=0;
        return;
    }
    if (u->page==WORLD) {
        if (control==CURSOR)
            ed->bank.biome=u->patch.biome=(u->patch.biome+BIOMES+delta%BIOMES)%BIOMES;
        if (control==VALUE) ed->bank.hall=u->patch.hall=adjust(u->patch.hall,delta,0,8);
        u->saved=0;
        return;
    }
    if (control==ATTACK || control==TUNING) {
        if (control==ATTACK)
            ed->bank.attack[u->slot]=u->patch.attack=adjust(u->patch.attack,delta,0,250);
        else ed->bank.stone_tune=u->patch.stone_tune=adjust(u->patch.stone_tune,delta,0,1);
        u->saved=0;
        return;
    }
    if (control==CURSOR) {
        u->cursor=(u->cursor+p->length+delta%p->length)%p->length;
        return;
    }
    if (control==SLOT) {
        u->slot=(u->slot+SLOTS+delta%SLOTS)%SLOTS;
        ed->bank.slot=u->slot;
        u->patch.tone=ed->bank.tone[u->slot];
        u->patch.attack=ed->bank.attack[u->slot];
        *p=ed->bank.patterns[u->slot];
        u->cursor=0;
        u->patch.revision++;
    } else if (control==LENGTH) {
        p->length=adjust(p->length,delta,1,STEPS);
        if (u->cursor>=p->length) u->cursor=p->length-1;
        u->patch.revision++;
    } else if (control==VALUE) {
        if (u->page==SEQ) p->stone[u->cursor]=adjust(p->stone[u->cursor],delta,0,STONES-1);
        if (u->page==FX) p->grit=adjust(p->grit,delta,0,8);
        if (u->page==ENV) p->decay=adjust(p->decay,delta,0,8);
        if (u->page==LFO) p->depth=adjust(p->depth,delta,0,8);
    }
    u->saved=0;
    ed->bank.patterns[u->slot]=*p;
}

void sync_patch(Sequence *seq,Patch patch)
{
    if (seq->patch.revision!=patch.revision || seq->next>=patch.pattern.length) {
        seq->next=seq->phase=seq->last=0;
    }
    seq->patch=patch;
}

int sequence_stone(const Sequence *seq,int fallback,int backwards)
{
    const Pattern *p=&seq->patch.pattern;
    if (!seq->patch.enabled || !p->length) return fallback;
    int index=backwards ? (seq->next+p->length-1)%p->length : seq->next;
    return p->stone[index];
}

int sequence_hit(Sequence *seq,int fallback,int backwards)
{
    int stone=sequence_stone(seq,fallback,backwards);
    int n=seq->patch.pattern.length;
    if (!n) return stone;
    if (seq->patch.enabled) {
        seq->next=(seq->next+(backwards ? n-1 : 1))%n;
        seq->last=backwards ? seq->next : (seq->next+n-1)%n;
    }
    seq->phase=(seq->phase+(backwards ? 7 : 1))%8;
    return stone;
}

/* Strike-synchronized triangle wave, from full level down to one half. */
int accent(const Sequence *seq)
{
    int t=seq->phase;
    return 64-(t>4 ? 8-t : t)*seq->patch.pattern.depth;
}
