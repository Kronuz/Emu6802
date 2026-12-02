// Runs Emu6802's Procesa(), built as is from PROCESA.CPP, against
// Motorola 6800 reference results computed by hand from the programming manual.
#include "procesa.cpp"
#include <cstdio>
#include <cstring>
#include <initializer_list>

void Puertos() {}
void ShowMouse(int) {}

static unsigned char mem[0x10000 + 16];

static void flags(char *out, unsigned cc) {
  const char *n = "HINZVC";
  for (int i = 0; i < 6; i++) out[i] = (cc & (0x20 >> i)) ? n[i] : '-';
  out[6] = 0;
}

struct Res { unsigned a, b, cc, sp, pc, m; };

static Res run(unsigned a, unsigned b, unsigned cc, std::initializer_list<int> prog,
               int steps = 1, unsigned maddr = 0x200, unsigned mval = 0) {
  memset(mem, 0, sizeof mem);
  Memoria.Raw_mem = (char *)mem;
  Micro.A = a; Micro.B = b; Micro.CC = cc; Micro.SP = 0x01ff; Micro.IX = 0;
  Micro.PC = 0x100;
  int i = 0;
  for (int x : prog) mem[0x100 + i++] = x;
  mem[maddr] = mval;
  for (int s = 0; s < steps; s++) Procesa();
  return {Micro.A, Micro.B, unsigned(Micro.CC & 0x3f), Micro.SP, Micro.PC, mem[maddr]};
}

static int fails = 0, total = 0;
static void check(const char *name, Res r, unsigned a, unsigned cc, const char *what) {
  char got[8], want[8];
  flags(got, r.cc); flags(want, cc);
  bool ok = (r.a == a) && (r.cc == cc);
  total++;
  if (!ok) fails++;
  printf("%-4s %-34s A=%02X flags=%s | real 6800: A=%02X flags=%s  %s\n",
         ok ? "ok" : "BUG", name, r.a, got, a, want, ok ? "" : what);
}

int main() {
  const unsigned H = 0x20, N = 0x08, Z = 0x04, V = 0x02, C = 0x01;
  check("ADDA #$01, A=$01", run(0x01, 0, 0, {0x8B, 0x01}), 0x02, 0, "");
  check("ADDA #$01, A=$FF", run(0xFF, 0, 0, {0x8B, 0x01}), 0x00, H | Z | C, "");
  check("LDAA #$80", run(0, 0, 0, {0x86, 0x80}), 0x80, N, "");
  check("ADDA #$01, A=$7F (overflow)", run(0x7F, 0, 0, {0x8B, 0x01}), 0x80, H | N | V,
        "V only computed when both inputs are negative; H read from result bit 4");
  check("ADDA #$00, A=$10 (no half-carry)", run(0x10, 0, 0, {0x8B, 0x00}), 0x10, 0,
        "H taken from result bit 4, not the carry out of bit 3");
  check("ADDA #$08 then DAA, A=$09", run(0x09, 0, 0, {0x8B, 0x08, 0x19}, 2), 0x17, H,
        "DAA ignores the half-carry, so 9+8 stays $11 (H itself is unaffected by DAA)");
  check("NEGA, A=$01", run(0x01, 0, 0, {0x40}), 0xFF, N | C,
        "V set for any negative result, not only $80");
  check("CBA, A=B=$01", run(0x01, 0x01, 0, {0x11}), 0x01, Z,
        "CBA's compare landed under BVS; CBA sets no Z/N/C");
  check("BVS (not taken), A=B=$01", run(0x01, 0x01, 0, {0x29, 0x02}), 0x01, 0,
        "a branch that should not touch flags runs the compare");

  check("CBA, A=$01 B=$02", run(0x01, 0x02, 0, {0x11}), 0x01, N | C, "");
  check("NEGA, A=$80", run(0x80, 0, 0, {0x40}), 0x80, N | V | C, "");
  check("NEGA, A=$00", run(0x00, 0, 0, {0x40}), 0x00, Z, "");
  check("ASL $0200, M=$40 (A unchanged)", run(0x00, 0, 0, {0x78, 0x02, 0x00}, 1, 0x200, 0x40), 0x00, N | V, "");
  check("SUBA #$80, A=$00", run(0x00, 0, 0, {0x80, 0x80}), 0x80, N | V | C, "");
  check("SUBA #$01, A=$80", run(0x80, 0, 0, {0x80, 0x01}), 0x7F, V, "");
  check("ADDA #$80, A=$80", run(0x80, 0, 0, {0x8B, 0x80}), 0x00, Z | V | C, "");
  check("CMPA #$01, A=$80", run(0x80, 0, 0, {0x81, 0x01}), 0x80, V, "");
  check("ADDA #$40, A=$40, V was set", run(0x40, 0, V, {0x8B, 0x40}), 0x80, N | V, "");
  check("ADDA #$01, A=$01, V was set", run(0x01, 0, V, {0x8B, 0x01}), 0x02, 0, "");
  check("ADDB #$0F, B=$01 (A shown)", run(0, 0x01, 0, {0xCB, 0x0F}), 0x00, H, "");
  check("ADCA #$00, A=$0F, C=1", run(0x0F, 0, C, {0x89, 0x00}), 0x10, H, "");
  check("ADDA #$55 then DAA, A=$45", run(0x45, 0, 0, {0x8B, 0x55, 0x19}, 2), 0x00, Z | C, "");
  check("ADDA #$27 then DAA, A=$15", run(0x15, 0, 0, {0x8B, 0x27, 0x19}, 2), 0x42, 0, "");
  Res w = run(0, 0, 0, {0x3E});
  // The frame, top down: PC+1 (low, high), IX (low, high), A, B, CC.
  bool wok = w.sp == 0x01ff - 7 && mem[0x1ff] == 0x01 && mem[0x1fe] == 0x01;
  if (!wok) fails++;
  total++;
  printf("%-4s %-34s SP moved %d bytes | real 6800: 7 bytes  %s\n", wok ? "ok" : "BUG",
         "WAI stack frame", 0x01ff - (int)w.sp, wok ? "" : "pushes PC low twice");

  Res m = run(0, 0, 0, {0x78, 0x02, 0x00}, 1, 0x200, 0x80);
  char got[8], want[8];
  flags(got, m.cc); flags(want, Z | V | C);
  bool mok = m.m == 0 && m.cc == (Z | V | C);
  if (!mok) fails++;
  total++;
  printf("%-4s %-34s M=%02X flags=%s | real 6800: M=00 flags=%s  %s\n", mok ? "ok" : "BUG",
         "ASL $0200, M=$80", m.m, got, want, mok ? "" : "carry tests bit 8 of a byte: always 0");
  printf("\n%d of %d cases differ from the 6800\n", fails, total);
  return fails != 0;
}
