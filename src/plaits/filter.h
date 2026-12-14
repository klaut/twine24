#pragma once
// Topology-preserving SVF. Form g*h, g^2*h and h without a large tangent
// by multiplying through by cos^2(pi*f). Damping is 1/Q in Q14.
struct Svf {
    int low, band, gh, g2h, h;
    int residueLow, residueBand;
    void tune(u32 inc, int damping) {
        int si = sinp(inc >> 1), co = sinp((inc >> 1) + 0x40000000u);
        int sc = mul(si, co);
        int inv = reciprocal[limit((sc * damping + 262144) >> 19, 0, 1024)];
        gh = mul(sc, inv);
        g2h = mul(sq(si), inv);
        h = mul(sq(co), inv);
    }
    int tick(int input) {
        int diff = input - low;
        int bp = mul(diff, gh) + mul(h, band);
        int lp = low + mul(diff, g2h) + mul(gh, band);
        low = clip(2 * lp - low);
        band = clip(2 * bp - band);
        return bp;
    }
    int lp(int input) {
        int old = low;
        tick(input);
        return (low + old) >> 1;
    }
};
