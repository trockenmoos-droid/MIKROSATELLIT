#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <juce_core/juce_core.h>

// -----------------------------------------------------------------------------
//  Strand — the "genome" of one voice.
//
//  A sequence of bases (0=A, 1=C, 2=G, 3=T) built from a repeat motif. Each base
//  also remembers its reference identity ("orig") so substitutions can be found
//  and reverted. Insertions/deletions are kept on an undo stack so that repair
//  can roll them back, most recent first. Ops pushed off the bottom of the stack
//  become permanent for the life of the note (or the lineage, with Inherit on).
//
//  This is a sound-design state machine, not a biological model.
//  No allocation happens here: everything is fixed-size so it is audio-safe.
// -----------------------------------------------------------------------------
struct Strand
{
    static constexpr int kMax = 320;
    static constexpr int kOpMax = 48;
    static constexpr int kOpBases = 8;

    std::array<uint8_t, kMax> base {}, orig {};
    int len = 0;

    struct Op { bool insertion = false; int pos = 0; int n = 0; uint8_t b[kOpBases] {}, o[kOpBases] {}; };
    std::array<Op, kOpMax> ops {};
    int numOps = 0;

    void setFromMotif (const uint8_t* motif, int motifLen, int repeats)
    {
        len = 0;
        for (int r = 0; r < repeats; ++r)
            for (int i = 0; i < motifLen && len < kMax; ++i)
            {
                base[(size_t) len] = orig[(size_t) len] = motif[i];
                ++len;
            }
        numOps = 0;
    }

    int substitutions() const
    {
        int s = 0;
        for (int i = 0; i < len; ++i) s += (base[(size_t) i] != orig[(size_t) i]) ? 1 : 0;
        return s;
    }

    int load() const { return substitutions() + numOps; }

    // ---- primitive edits -----------------------------------------------------
    bool insertAt (int pos, const uint8_t* b, const uint8_t* o, int n)
    {
        if (n <= 0 || len + n > kMax || pos < 0 || pos > len) return false;
        std::memmove (&base[(size_t) (pos + n)], &base[(size_t) pos], (size_t) (len - pos));
        std::memmove (&orig[(size_t) (pos + n)], &orig[(size_t) pos], (size_t) (len - pos));
        for (int i = 0; i < n; ++i) { base[(size_t) (pos + i)] = b[i]; orig[(size_t) (pos + i)] = o[i]; }
        len += n;
        return true;
    }

    bool eraseAt (int pos, int n)
    {
        if (n <= 0 || pos < 0 || pos + n > len) return false;
        std::memmove (&base[(size_t) pos], &base[(size_t) (pos + n)], (size_t) (len - pos - n));
        std::memmove (&orig[(size_t) pos], &orig[(size_t) (pos + n)], (size_t) (len - pos - n));
        len -= n;
        return true;
    }

    void pushOp (const Op& op)
    {
        if (numOps == kOpMax)       // oldest event becomes permanent ("fixed")
        {
            for (int i = 1; i < kOpMax; ++i) ops[(size_t) (i - 1)] = ops[(size_t) i];
            --numOps;
        }
        ops[(size_t) numOps++] = op;
    }

    // ---- variation -----------------------------------------------------------
    // Slippage: gain or lose one repeat unit (in-frame) or, occasionally, a single
    // base (out-of-frame). Returns true if the strand changed.
    bool slip (juce::Random& rng, int unitLen, int minLen)
    {
        if (len == 0) return false;
        const bool singleBase = unitLen > 1 && rng.nextFloat() < 0.2f;
        const int n = juce::jmin (singleBase ? 1 : unitLen, kOpBases);
        const bool insertion = (len - n < minLen) ? true
                             : (len + n > kMax)   ? false
                             : rng.nextBool();
        Op op; op.insertion = insertion; op.n = n;

        if (insertion)
        {
            int pos = rng.nextInt (len + 1);
            int src = pos >= n ? pos - n : pos;           // duplicate the neighbouring stretch
            if (src + n > len) return false;
            for (int i = 0; i < n; ++i) { op.b[i] = base[(size_t) (src + i)]; op.o[i] = orig[(size_t) (src + i)]; }
            op.pos = pos;
            if (! insertAt (pos, op.b, op.o, n)) return false;
        }
        else
        {
            int pos = rng.nextInt (len - n + 1);
            for (int i = 0; i < n; ++i) { op.b[i] = base[(size_t) (pos + i)]; op.o[i] = orig[(size_t) (pos + i)]; }
            op.pos = pos;
            if (! eraseAt (pos, n)) return false;
        }
        pushOp (op);
        return true;
    }

    // Mismatch: swap one base for a different one.
    bool mismatch (juce::Random& rng)
    {
        if (len == 0) return false;
        const int pos = rng.nextInt (len);
        base[(size_t) pos] = (uint8_t) ((base[(size_t) pos] + 1 + rng.nextInt (3)) & 3);
        return true;
    }

    // ---- repair --------------------------------------------------------------
    // Reverts one substitution or undoes the most recent indel.
    bool repairOne (juce::Random& rng)
    {
        const int subs = substitutions();
        if (subs == 0 && numOps == 0) return false;

        if (subs > 0 && (numOps == 0 || rng.nextBool()))
        {
            int k = rng.nextInt (subs);
            for (int i = 0; i < len; ++i)
                if (base[(size_t) i] != orig[(size_t) i] && k-- == 0) { base[(size_t) i] = orig[(size_t) i]; return true; }
            return false;
        }

        const Op op = ops[(size_t) --numOps];
        if (op.insertion) eraseAt (op.pos, juce::jmin (op.n, len - op.pos));
        else              insertAt (juce::jmin (op.pos, len), op.b, op.o, op.n);
        return true;
    }
};
