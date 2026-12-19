// Render the actual Visual page for the web player. Audio stays in MP3 files.
#include "../build/host/twine24.cpp"
#define EX(n) extern "C" __attribute__((export_name(#n)))
static unsigned short pixels[480 * 256];
extern "C" {
unsigned op1f_cards_calling() asm("op1f_cards_calling");
void *op1f_cards_canvas() asm("op1f_cards_canvas");
unsigned op1f_cards_calling() { return 1; }
void *op1f_cards_canvas() { return pixels; }
int op1f_page_hold(const Op1fCard *, unsigned) { return 1; }
unsigned op1f_mask() { return 0; }
void op1f_unmask(unsigned) {}
const Op1fCard CARD = {};
}
static unsigned frameCounter;
static Op1fFrame frame(unsigned ms, unsigned shift) {
    for (auto &x : pixels)
        x = 0;
    return {sizeof(Op1fFrame), frameCounter++, ms, 7, 0, shift, 0, &CARD, 0, pixels};
}
static int values[] = {9, 50, 50, 50, 0, 0, 24, 95};
extern "C" int op1f_param_heard(const Op1fCard *, unsigned, unsigned, unsigned i, int *out) {
    *out = values[i];
    return 1;
}
EX(settings) int settings() { return int(values); }
EX(paint) int paint(unsigned ms, unsigned shift, int turn, int visual) {
    twine24::visual = visual;
    Op1fFrame f = frame(ms, shift);
    if (turn >= 0) {
        Op1fInput input{};
        input.bytes = sizeof input;
        input.what = OP1F_TURN;
        input.key = turn;
        input.turn = 1024;
        input.shift = shift;
        input.mine = 1;
        turn_hint(&input);
    }
    if (turn == -2) twine24::endHint();
    twine24::paintPage(pixels, 0, OP1F_SHOWN_UP, shift, &f);
    return (int)pixels;
}
EX(label) const char *label(int k) {
    return twine24::primaryLabel(values[0], k, values[1]);
}
EX(selection) int selection(int model, int control, int raw, int ochre) {
    auto v = twine24::choice(model, control, raw, ochre);
    return v.count * 256 + v.number;
}
