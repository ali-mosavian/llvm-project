// RUN: %clang_cc1 -triple i386-pc-none-code16 -fborland-extensions -std=gnu89 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,FAR
// RUN: %clang_cc1 -triple i386-pc-none-code16 -mcmodel=small -fborland-extensions -std=gnu89 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,NEAR

// `near` and `far` on a pointer to function state the distance of the code it
// points at: 2 or 4 bytes, called near or far, as Borland C++ 3.1 does.
typedef void (__near__ *N)(int);
typedef void (__far__ *F)(int);
static void __near__ nf(int x) {}
static void __far__ ff(int x) {}

// FAR: @sizes = {{.*}} [4 x i16] [i16 2, i16 4, i16 4, i16 12]
// NEAR: @sizes = {{.*}} [4 x i16] [i16 2, i16 4, i16 2, i16 12]
struct S { char name[8]; short n; N take; };
unsigned sizes[] = {sizeof(N), sizeof(F), sizeof(void (*)(int)), sizeof(struct S)};

// FAR: @np = {{.*}}global ptr @nf
// NEAR: @np = {{.*}}global ptr @nf
// CHECK: @fp = {{.*}}global ptr addrspace(1) {{.*}}@ff
// CHECK: @widened = {{.*}}global ptr addrspace(1) addrspacecast (ptr @nf to ptr addrspace(1))
N np = nf;
F fp = ff;
F widened = (F)nf;

// CHECK-LABEL: @call(
// A near-code model's own distance is not printed.
// FAR: call addrspace(0) void %{{.*}}(i16
// NEAR: call void %{{.*}}(i16
// CHECK: call addrspace(1) void %{{.*}}(i16
void call(void) {
  np(1);
  fp(2);
}

// A near pointer made far takes the code segment, not the data segment.
// CHECK-LABEL: @widen(
// CHECK: %[[CS:.*]] = call {{.*}}i16 asm sideeffect inteldialect "mov ax, cs", "={ax}"()
// CHECK: inttoptr i32 %{{.*}} to ptr addrspace(1)
void widen(void) { fp = (F)np; }
