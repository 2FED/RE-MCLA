// M11 l122 guest single tile: a host transcription of BeginTiledRendering
// sub_8217A470 (TU2, generated/default/mcla_recomp.2.cpp, the function body
// from `REX_FUNC_PROLOGUE(0x8217A470);` to its `return;`), copied from our
// own generated code at the M11 codegen. It is the original instruction for
// instruction with ONE marked change: the budget immediate at 0x8217A688
// (rows mode) becomes RowsBudget(...) EDRAM tiles instead of the shift by 10.
// With `active` false, or any input other than the 1280x720 2-sample rows
// case without overlap, RowsBudget returns 1024 and the change block computes
// exactly the original expression, so the function is the original.
//
// Rules for this file (checked by tests/mcla_guest_single_tile_test.cpp,
// which compares the lines between TRANSCRIPTION-BEGIN and TRANSCRIPTION-END
// with the generated body after trimming leading whitespace):
// - lines starting with "//@" are our block annotations (the guest address
//   range each block reproduces) and are skipped by the comparison;
// - "// MCLA-CHANGE-BEGIN <n>" .. "// MCLA-CHANGE-END" replaces exactly <n>
//   generated lines, which the test names;
// - every other line must equal the generated line.
// If a codegen rerun changes sub_8217A470, the test fails: regenerate this
// body from the new generated function and re-apply the one change.
//
// Licence: our own recompiled guest code; no third-party code.

#include "mcla_guest_single_tile.h"

#include "mcla_init.h"

// clang-format off
void MclaGuestBeginTiledHost(PPCContext &ctx, uint8_t *base, bool active,
                             uint32_t &budget_used) {
	budget_used = mcla::guest_single_tile::kStockBudget;
// TRANSCRIPTION-BEGIN
//@ 0x8217A470-0x8217A4EC: prologue (save r14-r31 and LR, f31, frame 368); r4 -> 396(r1),
//@ r5 -> 404(r1), r3 -> r17 (surface wrapper), r6 -> r18 (samples), r7 -> r31 (flags),
//@ r8 -> r27 (overlap), f31 = float at 0x82001D14, r14 = 0x827D4330; the 7 clear words
//@ copied from r5, or (r5 null) depth f31, colour 0xFF000000, stencil 0.
	REX_FUNC_PROLOGUE(0x8217A470);
	PPCRegister temp{};
	uint32_t ea{};
	// mflr r12
	ctx.r12.u64 = ctx.lr;
	// bl 0x823d91c0
	ctx.lr = 0x8217A478;
	__savegprlr_14(ctx, base);
	// stfd f31,-160(r1)
	ctx.fpscr.disableFlushMode();
	REX_STORE_U64(ctx.r1.u32 + -160, ctx.f31.u64);
	// stwu r1,-368(r1)
	ea = -368 + ctx.r1.u32;
	REX_STORE_U32(ea, ctx.r1.u32);
	ctx.r1.u32 = ea;
	// lis r10,-32256
	ctx.r10.s64 = -2113929216;
	// stw r4,396(r1)
	REX_STORE_U32(ctx.r1.u32 + 396, ctx.r4.u32);
	// mr r11,r5
	ctx.r11.u64 = ctx.r5.u64;
	// mr r17,r3
	ctx.r17.u64 = ctx.r3.u64;
	// stw r11,404(r1)
	REX_STORE_U32(ctx.r1.u32 + 404, ctx.r11.u32);
	// mr r18,r6
	ctx.r18.u64 = ctx.r6.u64;
	// mr r31,r7
	ctx.r31.u64 = ctx.r7.u64;
	// lfs f31,7444(r10)
	temp.u32 = REX_LOAD_U32(ctx.r10.u32 + 7444);
	ctx.f31.f64 = double(temp.f32);
	// lis r10,-32131
	ctx.r10.s64 = -2105737216;
	// mr r27,r8
	ctx.r27.u64 = ctx.r8.u64;
	// li r15,0
	ctx.r15.s64 = 0;
	// cmplwi cr6,r11,0
	ctx.cr6.compare<uint32_t>(ctx.r11.u32, 0, ctx.xer);
	// addi r14,r10,17200
	ctx.r14.s64 = ctx.r10.s64 + 17200;
	// beq cr6,0x8217a4dc
	if (ctx.cr6.eq) goto loc_8217A4DC;
	// li r9,7
	ctx.r9.s64 = 7;
	// mr r10,r14
	ctx.r10.u64 = ctx.r14.u64;
	// mtctr r9
	ctx.ctr.u64 = ctx.r9.u64;
loc_8217A4C4:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A4C4);
	// lwz r9,0(r11)
	ctx.r9.u64 = REX_LOAD_U32(ctx.r11.u32 + 0);
	// addi r11,r11,4
	ctx.r11.s64 = ctx.r11.s64 + 4;
	// stw r9,0(r10)
	REX_STORE_U32(ctx.r10.u32 + 0, ctx.r9.u32);
	// addi r10,r10,4
	ctx.r10.s64 = ctx.r10.s64 + 4;
	// bdnz 0x8217a4c4
	--ctx.ctr.u64;
	if (ctx.ctr.u32 != 0) goto loc_8217A4C4;
	// b 0x8217a4f0
	goto loc_8217A4F0;
loc_8217A4DC:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A4DC);
	// lis r11,-256
	ctx.r11.s64 = -16777216;
	// stfs f31,0(r14)
	ctx.fpscr.disableFlushMode();
	temp.f32 = float(ctx.f31.f64);
	REX_STORE_U32(ctx.r14.u32 + 0, temp.u32);
	// mr r10,r15
	ctx.r10.u64 = ctx.r15.u64;
	// stw r11,8(r14)
	REX_STORE_U32(ctx.r14.u32 + 8, ctx.r11.u32);
	// stw r10,12(r14)
	REX_STORE_U32(ctx.r14.u32 + 12, ctx.r10.u32);
//@ 0x8217A4F0-0x8217A550: r20 = 0x82839258 (rectangles), flags -> +296, r16 = 0x827D430C
//@ (count at -104 = 0x827D42A4); width r28 / height r25 from the wrapper vtable +24 / +28,
//@ format r19 from wrapper +60.
loc_8217A4F0:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A4F0);
	// lis r11,-32124
	ctx.r11.s64 = -2105278464;
	// lis r8,-32131
	ctx.r8.s64 = -2105737216;
	// addi r20,r11,-28072
	ctx.r20.s64 = ctx.r11.s64 + -28072;
	// lis r11,-32131
	ctx.r11.s64 = -2105737216;
	// stw r8,96(r1)
	REX_STORE_U32(ctx.r1.u32 + 96, ctx.r8.u32);
	// lis r9,-32131
	ctx.r9.s64 = -2105737216;
	// cmplwi cr6,r17,0
	ctx.cr6.compare<uint32_t>(ctx.r17.u32, 0, ctx.xer);
	// stw r9,88(r1)
	REX_STORE_U32(ctx.r1.u32 + 88, ctx.r9.u32);
	// addi r16,r11,17164
	ctx.r16.s64 = ctx.r11.s64 + 17164;
	// stw r31,296(r20)
	REX_STORE_U32(ctx.r20.u32 + 296, ctx.r31.u32);
	// beq cr6,0x8217a554
	if (ctx.cr6.eq) goto loc_8217A554;
	// lwz r11,0(r17)
	ctx.r11.u64 = REX_LOAD_U32(ctx.r17.u32 + 0);
	// mr r3,r17
	ctx.r3.u64 = ctx.r17.u64;
	// lwz r10,24(r11)
	ctx.r10.u64 = REX_LOAD_U32(ctx.r11.u32 + 24);
	// mtctr r10
	ctx.ctr.u64 = ctx.r10.u64;
	// bctrl 
	ctx.lr = 0x8217A530;
	REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
	// lwz r9,0(r17)
	ctx.r9.u64 = REX_LOAD_U32(ctx.r17.u32 + 0);
	// mr r28,r3
	ctx.r28.u64 = ctx.r3.u64;
	// mr r3,r17
	ctx.r3.u64 = ctx.r17.u64;
	// lwz r8,28(r9)
	ctx.r8.u64 = REX_LOAD_U32(ctx.r9.u32 + 28);
	// mtctr r8
	ctx.ctr.u64 = ctx.r8.u64;
	// bctrl 
	ctx.lr = 0x8217A548;
	REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
	// lwz r19,60(r17)
	ctx.r19.u64 = REX_LOAD_U32(ctx.r17.u32 + 60);
	// mr r25,r3
	ctx.r25.u64 = ctx.r3.u64;
	// b 0x8217a5b0
	goto loc_8217A5B0;
//@ 0x8217A554-0x8217A5AC: null wrapper: the display size from 0x827D426C / 0x827D4270 or
//@ 0x827D4274 / 0x827D4278 (by the TLS word +56 against 0x827D430C), format 2 (word 0x82839550 == 0) or 5 (0x8283954C + 4).
loc_8217A554:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A554);
	// lwz r11,0(r13)
	ctx.r11.u64 = REX_LOAD_U32(ctx.r13.u32 + 0);
	// li r7,56
	ctx.r7.s64 = 56;
	// lwz r10,0(r16)
	ctx.r10.u64 = REX_LOAD_U32(ctx.r16.u32 + 0);
	// lwzx r11,r7,r11
	ctx.r11.u64 = REX_LOAD_U32(ctx.r7.u32 + ctx.r11.u32);
	// cmplw cr6,r10,r11
	ctx.cr6.compare<uint32_t>(ctx.r10.u32, ctx.r11.u32, ctx.xer);
	// bne cr6,0x8217a574
	if (!ctx.cr6.eq) goto loc_8217A574;
	// lwz r28,17004(r9)
	ctx.r28.u64 = REX_LOAD_U32(ctx.r9.u32 + 17004);
	// b 0x8217a57c
	goto loc_8217A57C;
loc_8217A574:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A574);
	// lis r9,-32131
	ctx.r9.s64 = -2105737216;
	// lwz r28,17012(r9)
	ctx.r28.u64 = REX_LOAD_U32(ctx.r9.u32 + 17012);
loc_8217A57C:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A57C);
	// cmplw cr6,r10,r11
	ctx.cr6.compare<uint32_t>(ctx.r10.u32, ctx.r11.u32, ctx.xer);
	// bne cr6,0x8217a58c
	if (!ctx.cr6.eq) goto loc_8217A58C;
	// lwz r25,17008(r8)
	ctx.r25.u64 = REX_LOAD_U32(ctx.r8.u32 + 17008);
	// b 0x8217a594
	goto loc_8217A594;
loc_8217A58C:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A58C);
	// lis r11,-32131
	ctx.r11.s64 = -2105737216;
	// lwz r25,17016(r11)
	ctx.r25.u64 = REX_LOAD_U32(ctx.r11.u32 + 17016);
loc_8217A594:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A594);
	// lis r11,-32124
	ctx.r11.s64 = -2105278464;
	// addi r10,r11,-27316
	ctx.r10.s64 = ctx.r11.s64 + -27316;
	// lwz r11,4(r10)
	ctx.r11.u64 = REX_LOAD_U32(ctx.r10.u32 + 4);
	// subfic r9,r11,0
	ctx.xer.ca = ctx.r11.u32 <= 0;
	ctx.r9.u64 = static_cast<uint64_t>(0) - ctx.r11.u64;
	// subfe r8,r9,r9
	temp.u8 = (~ctx.r9.u32 + ctx.r9.u32 < ~ctx.r9.u32) | (~ctx.r9.u32 + ctx.r9.u32 + ctx.xer.ca < ctx.xer.ca);
	ctx.r8.u64 = ~ctx.r9.u64 + ctx.r9.u64 + ctx.xer.ca;
	ctx.xer.ca = temp.u8;
	// clrlwi r11,r8,30
	ctx.r11.u64 = ctx.r8.u32 & 0x3;
	// addi r19,r11,2
	ctx.r19.s64 = ctx.r11.s64 + 2;
//@ 0x8217A5B0-0x8217A5E8: r7 = width, r8 = height; EDRAM tile r10 x r11 = 80x16 (<= 1 sample),
//@ 80x8 (2), 40x8 (otherwise).
loc_8217A5B0:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A5B0);
	// mr r7,r28
	ctx.r7.u64 = ctx.r28.u64;
	// mr r8,r25
	ctx.r8.u64 = ctx.r25.u64;
	// cmpwi cr6,r18,1
	ctx.cr6.compare<int32_t>(ctx.r18.s32, 1, ctx.xer);
	// bgt cr6,0x8217a5c8
	if (ctx.cr6.gt) goto loc_8217A5C8;
	// li r10,80
	ctx.r10.s64 = 80;
	// b 0x8217a5dc
	goto loc_8217A5DC;
loc_8217A5C8:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A5C8);
	// cmpwi cr6,r18,2
	ctx.cr6.compare<int32_t>(ctx.r18.s32, 2, ctx.xer);
	// bne cr6,0x8217a5d8
	if (!ctx.cr6.eq) goto loc_8217A5D8;
	// li r10,80
	ctx.r10.s64 = 80;
	// b 0x8217a5e8
	goto loc_8217A5E8;
loc_8217A5D8:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A5D8);
	// li r10,40
	ctx.r10.s64 = 40;
loc_8217A5DC:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A5DC);
	// cmpwi cr6,r18,1
	ctx.cr6.compare<int32_t>(ctx.r18.s32, 1, ctx.xer);
	// li r11,16
	ctx.r11.s64 = 16;
	// ble cr6,0x8217a5ec
	if (!ctx.cr6.gt) goto loc_8217A5EC;
loc_8217A5E8:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A5E8);
	// li r11,8
	ctx.r11.s64 = 8;
//@ 0x8217A5EC-0x8217A67C: flags bit 0 (kept at 80(r1)); set: the column rule (budget shift
//@ at 0x8217A600, NOT changed), count -> 0x827D42A4, r7 = columns, r8 = height.
loc_8217A5EC:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A5EC);
	// clrlwi r9,r31,31
	ctx.r9.u64 = ctx.r31.u32 & 0x1;
	// stw r9,80(r1)
	REX_STORE_U32(ctx.r1.u32 + 80, ctx.r9.u32);
	// cmplwi cr6,r9,0
	ctx.cr6.compare<uint32_t>(ctx.r9.u32, 0, ctx.xer);
	// beq cr6,0x8217a680
	if (ctx.cr6.eq) goto loc_8217A680;
	// addi r9,r25,31
	ctx.r9.s64 = ctx.r25.s64 + 31;
	// rlwinm r5,r10,10,0,21
	ctx.r5.u64 = __builtin_rotateleft64(ctx.r10.u32 | (ctx.r10.u64 << 32), 10) & 0xFFFFFC00;
	// rlwinm r4,r9,0,0,26
	ctx.r4.u64 = __builtin_rotateleft64(ctx.r9.u32 | (ctx.r9.u64 << 32), 0) & 0xFFFFFFE0;
	// li r9,160
	ctx.r9.s64 = 160;
	// divw r3,r4,r11
	ctx.r3.u64 = uint32_t((ctx.r11.s32 && !(ctx.r4.s32 == INT32_MIN && ctx.r11.s32 == -1)) ? ctx.r4.s32 / ctx.r11.s32 : 0);
	// rotlwi r7,r4,1
	ctx.r7.u64 = __builtin_rotateleft32(ctx.r4.u32, 1);
	// divw r10,r5,r3
	ctx.r10.u64 = uint32_t((ctx.r3.s32 && !(ctx.r5.s32 == INT32_MIN && ctx.r3.s32 == -1)) ? ctx.r5.s32 / ctx.r3.s32 : 0);
	// addi r7,r7,-1
	ctx.r7.s64 = ctx.r7.s64 + -1;
	// divwu r10,r10,r9
	ctx.r10.u64 = uint32_t(ctx.r9.u32 ? ctx.r10.u32 / ctx.r9.u32 : 0);
	// andc r31,r11,r7
	ctx.r31.u64 = ctx.r11.u64 & ~ctx.r7.u64;
	// rlwinm r6,r10,2,0,29
	ctx.r6.u64 = __builtin_rotateleft64(ctx.r10.u32 | (ctx.r10.u64 << 32), 2) & 0xFFFFFFFC;
	// twllei r11,0
	if (ctx.r11.s32 == 0 || ctx.r11.u32 < 0u) ppc_trap(ctx, base, 0);
	// add r11,r10,r6
	ctx.r11.u64 = ctx.r10.u64 + ctx.r6.u64;
	// rlwinm r4,r27,1,0,30
	ctx.r4.u64 = __builtin_rotateleft64(ctx.r27.u32 | (ctx.r27.u64 << 32), 1) & 0xFFFFFFFE;
	// rlwinm r7,r11,5,0,26
	ctx.r7.u64 = __builtin_rotateleft64(ctx.r11.u32 | (ctx.r11.u64 << 32), 5) & 0xFFFFFFE0;
	// rotlwi r5,r5,1
	ctx.r5.u64 = __builtin_rotateleft32(ctx.r5.u32, 1);
	// subf r11,r4,r7
	ctx.r11.u64 = ctx.r7.u64 - ctx.r4.u64;
	// addi r10,r5,-1
	ctx.r10.s64 = ctx.r5.s64 + -1;
	// add r11,r11,r28
	ctx.r11.u64 = ctx.r11.u64 + ctx.r28.u64;
	// subf r6,r27,r7
	ctx.r6.u64 = ctx.r7.u64 - ctx.r27.u64;
	// addi r4,r11,-1
	ctx.r4.s64 = ctx.r11.s64 + -1;
	// andc r5,r3,r10
	ctx.r5.u64 = ctx.r3.u64 & ~ctx.r10.u64;
	// rotlwi r10,r4,1
	ctx.r10.u64 = __builtin_rotateleft32(ctx.r4.u32, 1);
	// divw r11,r4,r6
	ctx.r11.u64 = uint32_t((ctx.r6.s32 && !(ctx.r4.s32 == INT32_MIN && ctx.r6.s32 == -1)) ? ctx.r4.s32 / ctx.r6.s32 : 0);
	// twllei r3,0
	if (ctx.r3.s32 == 0 || ctx.r3.u32 < 0u) ppc_trap(ctx, base, 0);
	// addi r3,r10,-1
	ctx.r3.s64 = ctx.r10.s64 + -1;
	// stw r11,-104(r16)
	REX_STORE_U32(ctx.r16.u32 + -104, ctx.r11.u32);
	// twlgei r31,-1
	if (ctx.r31.s32 == -1 || ctx.r31.u32 > 4294967295u) ppc_trap(ctx, base, 0);
	// andc r11,r6,r3
	ctx.r11.u64 = ctx.r6.u64 & ~ctx.r3.u64;
	// twllei r6,0
	if (ctx.r6.s32 == 0 || ctx.r6.u32 < 0u) ppc_trap(ctx, base, 0);
	// twlgei r5,-1
	if (ctx.r5.s32 == -1 || ctx.r5.u32 > 4294967295u) ppc_trap(ctx, base, 0);
	// twlgei r11,-1
	if (ctx.r11.s32 == -1 || ctx.r11.u32 > 4294967295u) ppc_trap(ctx, base, 0);
	// b 0x8217a700
	goto loc_8217A700;
//@ 0x8217A680-0x8217A6FC: the row rule: padded width, tiles per row r31, rows r8 =
//@ (r5 / r31) & ~31, count = (rows - 2 overlap + height - 1) / (rows - overlap) -> 0x827D42A4;
//@ the compiler trap checks follow. The ONE change is at 0x8217A688.
loc_8217A680:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A680);
	// addi r8,r28,159
	ctx.r8.s64 = ctx.r28.s64 + 159;
	// li r9,160
	ctx.r9.s64 = 160;
	// rlwinm r5,r11,10,0,21
// MCLA-CHANGE-BEGIN 1
//@ 0x8217A688: r5 = tile height x budget. The original is the shift by 10
//@ (1024 EDRAM tiles). r18 = samples, r28 = width, r25 = height, r27 =
//@ overlap, all set before 0x8217A5B0. With budget 1024 this is the
//@ original expression itself.
	budget_used = mcla::guest_single_tile::RowsBudget(active, ctx.r18.s32, ctx.r28.s32, ctx.r25.s32, ctx.r27.s32);
	if (budget_used == mcla::guest_single_tile::kStockBudget) {
		ctx.r5.u64 = __builtin_rotateleft64(ctx.r11.u32 | (ctx.r11.u64 << 32), 10) & 0xFFFFFC00;
	} else {
		ctx.r5.u64 = static_cast<uint32_t>(ctx.r11.u32 * budget_used);
	}
// MCLA-CHANGE-END
	// divwu r11,r8,r9
	ctx.r11.u64 = uint32_t(ctx.r9.u32 ? ctx.r8.u32 / ctx.r9.u32 : 0);
	// rlwinm r4,r27,1,0,30
	ctx.r4.u64 = __builtin_rotateleft64(ctx.r27.u32 | (ctx.r27.u64 << 32), 1) & 0xFFFFFFFE;
	// rlwinm r8,r11,2,0,29
	ctx.r8.u64 = __builtin_rotateleft64(ctx.r11.u32 | (ctx.r11.u64 << 32), 2) & 0xFFFFFFFC;
	// rotlwi r6,r5,1
	ctx.r6.u64 = __builtin_rotateleft32(ctx.r5.u32, 1);
	// add r3,r11,r8
	ctx.r3.u64 = ctx.r11.u64 + ctx.r8.u64;
	// twllei r10,0
	if (ctx.r10.s32 == 0 || ctx.r10.u32 < 0u) ppc_trap(ctx, base, 0);
	// rlwinm r3,r3,5,0,26
	ctx.r3.u64 = __builtin_rotateleft64(ctx.r3.u32 | (ctx.r3.u64 << 32), 5) & 0xFFFFFFE0;
	// addi r6,r6,-1
	ctx.r6.s64 = ctx.r6.s64 + -1;
	// divw r31,r3,r10
	ctx.r31.u64 = uint32_t((ctx.r10.s32 && !(ctx.r3.s32 == INT32_MIN && ctx.r10.s32 == -1)) ? ctx.r3.s32 / ctx.r10.s32 : 0);
	// rotlwi r11,r3,1
	ctx.r11.u64 = __builtin_rotateleft32(ctx.r3.u32, 1);
	// divw r8,r5,r31
	ctx.r8.u64 = uint32_t((ctx.r31.s32 && !(ctx.r5.s32 == INT32_MIN && ctx.r31.s32 == -1)) ? ctx.r5.s32 / ctx.r31.s32 : 0);
	// addi r5,r11,-1
	ctx.r5.s64 = ctx.r11.s64 + -1;
	// rlwinm r8,r8,0,0,26
	ctx.r8.u64 = __builtin_rotateleft64(ctx.r8.u32 | (ctx.r8.u64 << 32), 0) & 0xFFFFFFE0;
	// andc r3,r10,r5
	ctx.r3.u64 = ctx.r10.u64 & ~ctx.r5.u64;
	// subf r11,r4,r8
	ctx.r11.u64 = ctx.r8.u64 - ctx.r4.u64;
	// subf r5,r27,r8
	ctx.r5.u64 = ctx.r8.u64 - ctx.r27.u64;
	// add r11,r11,r25
	ctx.r11.u64 = ctx.r11.u64 + ctx.r25.u64;
	// andc r4,r31,r6
	ctx.r4.u64 = ctx.r31.u64 & ~ctx.r6.u64;
	// addi r11,r11,-1
	ctx.r11.s64 = ctx.r11.s64 + -1;
	// twllei r31,0
	if (ctx.r31.s32 == 0 || ctx.r31.u32 < 0u) ppc_trap(ctx, base, 0);
	// rotlwi r10,r11,1
	ctx.r10.u64 = __builtin_rotateleft32(ctx.r11.u32, 1);
	// divw r11,r11,r5
	ctx.r11.u64 = uint32_t((ctx.r5.s32 && !(ctx.r11.s32 == INT32_MIN && ctx.r5.s32 == -1)) ? ctx.r11.s32 / ctx.r5.s32 : 0);
	// addi r10,r10,-1
	ctx.r10.s64 = ctx.r10.s64 + -1;
	// twlgei r3,-1
	if (ctx.r3.s32 == -1 || ctx.r3.u32 > 4294967295u) ppc_trap(ctx, base, 0);
	// stw r11,-104(r16)
	REX_STORE_U32(ctx.r16.u32 + -104, ctx.r11.u32);
	// andc r6,r5,r10
	ctx.r6.u64 = ctx.r5.u64 & ~ctx.r10.u64;
	// twllei r5,0
	if (ctx.r5.s32 == 0 || ctx.r5.u32 < 0u) ppc_trap(ctx, base, 0);
	// twlgei r4,-1
	if (ctx.r4.s32 == -1 || ctx.r4.u32 > 4294967295u) ppc_trap(ctx, base, 0);
	// twlgei r6,-1
	if (ctx.r6.s32 == -1 || ctx.r6.u32 > 4294967295u) ppc_trap(ctx, base, 0);
//@ 0x8217A700-0x8217A720: surface r24 = padded width of r7, r26 = (r8 + 31) & ~31; r21 = r31 = 0.
loc_8217A700:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A700);
	// addi r11,r7,159
	ctx.r11.s64 = ctx.r7.s64 + 159;
	// addi r10,r8,31
	ctx.r10.s64 = ctx.r8.s64 + 31;
	// divwu r11,r11,r9
	ctx.r11.u64 = uint32_t(ctx.r9.u32 ? ctx.r11.u32 / ctx.r9.u32 : 0);
	// rlwinm r26,r10,0,0,26
	ctx.r26.u64 = __builtin_rotateleft64(ctx.r10.u32 | (ctx.r10.u64 << 32), 0) & 0xFFFFFFE0;
	// rlwinm r10,r11,2,0,29
	ctx.r10.u64 = __builtin_rotateleft64(ctx.r11.u32 | (ctx.r11.u64 << 32), 2) & 0xFFFFFFFC;
	// mr r21,r15
	ctx.r21.u64 = ctx.r15.u64;
	// add r9,r11,r10
	ctx.r9.u64 = ctx.r11.u64 + ctx.r10.u64;
	// mr r31,r15
	ctx.r31.u64 = ctx.r15.u64;
	// rlwinm r24,r9,5,0,26
	ctx.r24.u64 = __builtin_rotateleft64(ctx.r9.u32 | (ctx.r9.u64 << 32), 5) & 0xFFFFFFE0;
//@ 0x8217A724-0x8217A7A8: the 8-slot cache (colour +384, depth +416, samples at
//@ 0x827D4284 + 4i): a slot matches on samples r18, wrapper width r24, height r26, format r19;
//@ an empty slot (0) creates, -1 is taken as is.
loc_8217A724:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A724);
	// addi r29,r20,384
	ctx.r29.s64 = ctx.r20.s64 + 384;
	// lis r23,-32124
	ctx.r23.s64 = -2105278464;
	// lis r22,-32124
	ctx.r22.s64 = -2105278464;
	// lwzx r30,r31,r29
	ctx.r30.u64 = REX_LOAD_U32(ctx.r31.u32 + ctx.r29.u32);
	// cmplwi cr6,r30,0
	ctx.cr6.compare<uint32_t>(ctx.r30.u32, 0, ctx.xer);
	// beq cr6,0x8217a7ac
	if (ctx.cr6.eq) goto loc_8217A7AC;
	// cmpwi cr6,r30,-1
	ctx.cr6.compare<int32_t>(ctx.r30.s32, -1, ctx.xer);
	// beq cr6,0x8217a864
	if (ctx.cr6.eq) goto loc_8217A864;
	// addi r11,r16,-136
	ctx.r11.s64 = ctx.r16.s64 + -136;
	// lwzx r10,r31,r11
	ctx.r10.u64 = REX_LOAD_U32(ctx.r31.u32 + ctx.r11.u32);
	// cmpw cr6,r10,r18
	ctx.cr6.compare<int32_t>(ctx.r10.s32, ctx.r18.s32, ctx.xer);
	// bne cr6,0x8217a798
	if (!ctx.cr6.eq) goto loc_8217A798;
	// lwz r11,0(r30)
	ctx.r11.u64 = REX_LOAD_U32(ctx.r30.u32 + 0);
	// mr r3,r30
	ctx.r3.u64 = ctx.r30.u64;
	// lwz r10,24(r11)
	ctx.r10.u64 = REX_LOAD_U32(ctx.r11.u32 + 24);
	// mtctr r10
	ctx.ctr.u64 = ctx.r10.u64;
	// bctrl 
	ctx.lr = 0x8217A768;
	REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
	// cmpw cr6,r3,r24
	ctx.cr6.compare<int32_t>(ctx.r3.s32, ctx.r24.s32, ctx.xer);
	// bne cr6,0x8217a798
	if (!ctx.cr6.eq) goto loc_8217A798;
	// lwzx r3,r31,r29
	ctx.r3.u64 = REX_LOAD_U32(ctx.r31.u32 + ctx.r29.u32);
	// lwz r11,0(r3)
	ctx.r11.u64 = REX_LOAD_U32(ctx.r3.u32 + 0);
	// lwz r10,28(r11)
	ctx.r10.u64 = REX_LOAD_U32(ctx.r11.u32 + 28);
	// mtctr r10
	ctx.ctr.u64 = ctx.r10.u64;
	// bctrl 
	ctx.lr = 0x8217A784;
	REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
	// cmpw cr6,r3,r26
	ctx.cr6.compare<int32_t>(ctx.r3.s32, ctx.r26.s32, ctx.xer);
	// bne cr6,0x8217a798
	if (!ctx.cr6.eq) goto loc_8217A798;
	// lwz r11,60(r30)
	ctx.r11.u64 = REX_LOAD_U32(ctx.r30.u32 + 60);
	// cmpw cr6,r11,r19
	ctx.cr6.compare<int32_t>(ctx.r11.s32, ctx.r19.s32, ctx.xer);
	// beq cr6,0x8217a864
	if (ctx.cr6.eq) goto loc_8217A864;
loc_8217A798:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A798);
	// addi r31,r31,4
	ctx.r31.s64 = ctx.r31.s64 + 4;
	// addi r21,r21,1
	ctx.r21.s64 = ctx.r21.s64 + 1;
	// cmpwi cr6,r31,32
	ctx.cr6.compare<int32_t>(ctx.r31.s32, 32, ctx.xer);
	// blt cr6,0x8217a724
	if (ctx.cr6.lt) goto loc_8217A724;
	// b 0x8217a86c
	goto loc_8217A86C;
//@ 0x8217A7AC-0x8217A860: create through the object at 0x82839D70, vtable +56: DEPTH
//@ (type 2, block r1+160: +164 samples, +178 = 1, +180 = 0) -> slot +416, then COLOUR (type 3, +180 = the
//@ depth surface: placed after it; +192 = word 0x828393D4, +200 = format) -> slot +384; samples.
loc_8217A7AC:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A7AC);
	// li r4,0
	ctx.r4.s64 = 0;
	// addi r3,r1,160
	ctx.r3.s64 = ctx.r1.s64 + 160;
	// bl 0x82180430
	ctx.lr = 0x8217A7B8;
	sub_82180430(ctx, base);
	// lwz r3,-25232(r23)
	ctx.r3.u64 = REX_LOAD_U32(ctx.r23.u32 + -25232);
	// clrlwi r11,r18,24
	ctx.r11.u64 = ctx.r18.u32 & 0xFF;
	// stb r15,160(r1)
	REX_STORE_U8(ctx.r1.u32 + 160, ctx.r15.u8);
	// li r10,1
	ctx.r10.s64 = 1;
	// stb r15,168(r1)
	REX_STORE_U8(ctx.r1.u32 + 168, ctx.r15.u8);
	// stw r11,164(r1)
	REX_STORE_U32(ctx.r1.u32 + 164, ctx.r11.u32);
	// lis r8,-32255
	ctx.r8.s64 = -2113863680;
	// stb r10,178(r1)
	REX_STORE_U8(ctx.r1.u32 + 178, ctx.r10.u8);
	// addi r9,r1,160
	ctx.r9.s64 = ctx.r1.s64 + 160;
	// stw r15,180(r1)
	REX_STORE_U32(ctx.r1.u32 + 180, ctx.r15.u32);
	// addi r4,r8,-27860
	ctx.r4.s64 = ctx.r8.s64 + -27860;
	// li r8,32
	ctx.r8.s64 = 32;
	// mr r7,r26
	ctx.r7.u64 = ctx.r26.u64;
	// mr r6,r24
	ctx.r6.u64 = ctx.r24.u64;
	// li r5,2
	ctx.r5.s64 = 2;
	// lwz r11,0(r3)
	ctx.r11.u64 = REX_LOAD_U32(ctx.r3.u32 + 0);
	// lwz r10,56(r11)
	ctx.r10.u64 = REX_LOAD_U32(ctx.r11.u32 + 56);
	// mtctr r10
	ctx.ctr.u64 = ctx.r10.u64;
	// bctrl 
	ctx.lr = 0x8217A804;
	REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
	// lwz r10,-27692(r22)
	ctx.r10.u64 = REX_LOAD_U32(ctx.r22.u32 + -27692);
	// addi r8,r20,416
	ctx.r8.s64 = ctx.r20.s64 + 416;
	// lwz r11,-25232(r23)
	ctx.r11.u64 = REX_LOAD_U32(ctx.r23.u32 + -25232);
	// rlwinm r31,r21,2,0,29
	ctx.r31.u64 = __builtin_rotateleft64(ctx.r21.u32 | (ctx.r21.u64 << 32), 2) & 0xFFFFFFFC;
	// stw r3,180(r1)
	REX_STORE_U32(ctx.r1.u32 + 180, ctx.r3.u32);
	// stw r19,200(r1)
	REX_STORE_U32(ctx.r1.u32 + 200, ctx.r19.u32);
	// lis r7,-32255
	ctx.r7.s64 = -2113863680;
	// addi r9,r1,160
	ctx.r9.s64 = ctx.r1.s64 + 160;
	// stw r10,192(r1)
	REX_STORE_U32(ctx.r1.u32 + 192, ctx.r10.u32);
	// addi r4,r7,-27880
	ctx.r4.s64 = ctx.r7.s64 + -27880;
	// mr r7,r26
	ctx.r7.u64 = ctx.r26.u64;
	// stwx r3,r31,r8
	REX_STORE_U32(ctx.r31.u32 + ctx.r8.u32, ctx.r3.u32);
	// li r8,32
	ctx.r8.s64 = 32;
	// lwz r6,0(r11)
	ctx.r6.u64 = REX_LOAD_U32(ctx.r11.u32 + 0);
	// li r5,3
	ctx.r5.s64 = 3;
	// mr r3,r11
	ctx.r3.u64 = ctx.r11.u64;
	// lwz r10,56(r6)
	ctx.r10.u64 = REX_LOAD_U32(ctx.r6.u32 + 56);
	// mr r6,r24
	ctx.r6.u64 = ctx.r24.u64;
	// mtctr r10
	ctx.ctr.u64 = ctx.r10.u64;
	// bctrl 
	ctx.lr = 0x8217A854;
	REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
	// addi r9,r20,384
	ctx.r9.s64 = ctx.r20.s64 + 384;
	// addi r8,r16,-136
	ctx.r8.s64 = ctx.r16.s64 + -136;
	// stwx r3,r31,r9
	REX_STORE_U32(ctx.r31.u32 + ctx.r9.u32, ctx.r3.u32);
	// stwx r18,r31,r8
	REX_STORE_U32(ctx.r31.u32 + ctx.r8.u32, ctx.r18.u32);
//@ 0x8217A864-0x8217A878: slot index >= 8: sub_821BD618(0x820092B0, 8).
loc_8217A864:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A864);
	// cmpwi cr6,r21,8
	ctx.cr6.compare<int32_t>(ctx.r21.s32, 8, ctx.xer);
	// blt cr6,0x8217a87c
	if (ctx.cr6.lt) goto loc_8217A87C;
loc_8217A86C:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A86C);
	// lis r11,-32255
	ctx.r11.s64 = -2113863680;
	// li r4,8
	ctx.r4.s64 = 8;
	// addi r3,r11,-27984
	ctx.r3.s64 = ctx.r11.s64 + -27984;
	// bl 0x821bd618
	ctx.lr = 0x8217A87C;
	sub_821BD618(ctx, base);
//@ 0x8217A87C-0x8217A918: +448 = wrapper r17, +452 = r4; per tile i (count at 0x827D42A4)
//@ the rectangle at 0x82839258 + 16 i: columns [i(c-o), 0, min(..+c, w), h], rows
//@ [0, i(r-o), w, min(..+r, h)].
loc_8217A87C:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A87C);
	// lwz r11,396(r1)
	ctx.r11.u64 = REX_LOAD_U32(ctx.r1.u32 + 396);
	// lwz r8,-104(r16)
	ctx.r8.u64 = REX_LOAD_U32(ctx.r16.u32 + -104);
	// stw r17,448(r20)
	REX_STORE_U32(ctx.r20.u32 + 448, ctx.r17.u32);
	// cmpwi cr6,r8,0
	ctx.cr6.compare<int32_t>(ctx.r8.s32, 0, ctx.xer);
	// stw r11,452(r20)
	REX_STORE_U32(ctx.r20.u32 + 452, ctx.r11.u32);
	// ble cr6,0x8217a91c
	if (!ctx.cr6.gt) goto loc_8217A91C;
	// lwz r7,80(r1)
	ctx.r7.u64 = REX_LOAD_U32(ctx.r1.u32 + 80);
	// li r10,1
	ctx.r10.s64 = 1;
	// addi r11,r20,4
	ctx.r11.s64 = ctx.r20.s64 + 4;
loc_8217A8A0:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A8A0);
	// cmplwi cr6,r7,0
	ctx.cr6.compare<uint32_t>(ctx.r7.u32, 0, ctx.xer);
	// addi r5,r10,-1
	ctx.r5.s64 = ctx.r10.s64 + -1;
	// beq cr6,0x8217a8dc
	if (ctx.cr6.eq) goto loc_8217A8DC;
	// subf r6,r27,r24
	ctx.r6.u64 = ctx.r24.u64 - ctx.r27.u64;
	// stw r15,0(r11)
	REX_STORE_U32(ctx.r11.u32 + 0, ctx.r15.u32);
	// mullw r9,r10,r6
	ctx.r9.s64 = int64_t(ctx.r10.s32) * int64_t(ctx.r6.s32);
	// mullw r4,r5,r6
	ctx.r4.s64 = int64_t(ctx.r5.s32) * int64_t(ctx.r6.s32);
	// stw r4,-4(r11)
	REX_STORE_U32(ctx.r11.u32 + -4, ctx.r4.u32);
	// add r9,r9,r27
	ctx.r9.u64 = ctx.r9.u64 + ctx.r27.u64;
	// cmpw cr6,r28,r9
	ctx.cr6.compare<int32_t>(ctx.r28.s32, ctx.r9.s32, ctx.xer);
	// bge cr6,0x8217a8d0
	if (!ctx.cr6.lt) goto loc_8217A8D0;
	// mr r9,r28
	ctx.r9.u64 = ctx.r28.u64;
loc_8217A8D0:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A8D0);
	// stw r9,4(r11)
	REX_STORE_U32(ctx.r11.u32 + 4, ctx.r9.u32);
	// stw r25,8(r11)
	REX_STORE_U32(ctx.r11.u32 + 8, ctx.r25.u32);
	// b 0x8217a908
	goto loc_8217A908;
loc_8217A8DC:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A8DC);
	// subf r6,r27,r26
	ctx.r6.u64 = ctx.r26.u64 - ctx.r27.u64;
	// stw r28,4(r11)
	REX_STORE_U32(ctx.r11.u32 + 4, ctx.r28.u32);
	// stw r15,-4(r11)
	REX_STORE_U32(ctx.r11.u32 + -4, ctx.r15.u32);
	// mullw r9,r10,r6
	ctx.r9.s64 = int64_t(ctx.r10.s32) * int64_t(ctx.r6.s32);
	// mullw r4,r5,r6
	ctx.r4.s64 = int64_t(ctx.r5.s32) * int64_t(ctx.r6.s32);
	// stw r4,0(r11)
	REX_STORE_U32(ctx.r11.u32 + 0, ctx.r4.u32);
	// add r9,r9,r27
	ctx.r9.u64 = ctx.r9.u64 + ctx.r27.u64;
	// cmpw cr6,r25,r9
	ctx.cr6.compare<int32_t>(ctx.r25.s32, ctx.r9.s32, ctx.xer);
	// bge cr6,0x8217a904
	if (!ctx.cr6.lt) goto loc_8217A904;
	// mr r9,r25
	ctx.r9.u64 = ctx.r25.u64;
loc_8217A904:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A904);
	// stw r9,8(r11)
	REX_STORE_U32(ctx.r11.u32 + 8, ctx.r9.u32);
loc_8217A908:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A908);
	// addi r10,r10,1
	ctx.r10.s64 = ctx.r10.s64 + 1;
	// addi r11,r11,16
	ctx.r11.s64 = ctx.r11.s64 + 16;
	// addi r9,r10,-1
	ctx.r9.s64 = ctx.r10.s64 + -1;
	// cmpw cr6,r9,r8
	ctx.cr6.compare<int32_t>(ctx.r9.s32, ctx.r8.s32, ctx.xer);
	// blt cr6,0x8217a8a0
	if (ctx.cr6.lt) goto loc_8217A8A0;
//@ 0x8217A91C-0x8217AA30: sub_82415D78(device, r1+128), sub_82183C40(colour, word
//@ 0x828393D4), object vtable +60(colour, depth); clear colour bytes to floats (x 1/255 at
//@ 0x82003C04) -> r1+112..124; size -> 0x827D426C / 0x827D4270.
loc_8217A91C:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217A91C);
	// lis r29,-32124
	ctx.r29.s64 = -2105278464;
	// addi r4,r1,128
	ctx.r4.s64 = ctx.r1.s64 + 128;
	// lwz r3,-28076(r29)
	ctx.r3.u64 = REX_LOAD_U32(ctx.r29.u32 + -28076);
	// bl 0x82415d78
	ctx.lr = 0x8217A92C;
	sub_82415D78(ctx, base);
	// addi r30,r20,384
	ctx.r30.s64 = ctx.r20.s64 + 384;
	// lwz r4,-27692(r22)
	ctx.r4.u64 = REX_LOAD_U32(ctx.r22.u32 + -27692);
	// rlwinm r31,r21,2,0,29
	ctx.r31.u64 = __builtin_rotateleft64(ctx.r21.u32 | (ctx.r21.u64 << 32), 2) & 0xFFFFFFFC;
	// lwzx r3,r31,r30
	ctx.r3.u64 = REX_LOAD_U32(ctx.r31.u32 + ctx.r30.u32);
	// bl 0x82183c40
	ctx.lr = 0x8217A940;
	sub_82183C40(ctx, base);
	// addi r11,r20,416
	ctx.r11.s64 = ctx.r20.s64 + 416;
	// lwz r3,-25232(r23)
	ctx.r3.u64 = REX_LOAD_U32(ctx.r23.u32 + -25232);
	// lwzx r5,r31,r30
	ctx.r5.u64 = REX_LOAD_U32(ctx.r31.u32 + ctx.r30.u32);
	// li r10,0
	ctx.r10.s64 = 0;
	// li r9,-1
	ctx.r9.s64 = -1;
	// li r8,1
	ctx.r8.s64 = 1;
	// li r7,0
	ctx.r7.s64 = 0;
	// lwzx r6,r31,r11
	ctx.r6.u64 = REX_LOAD_U32(ctx.r31.u32 + ctx.r11.u32);
	// li r4,0
	ctx.r4.s64 = 0;
	// lwz r11,0(r3)
	ctx.r11.u64 = REX_LOAD_U32(ctx.r3.u32 + 0);
	// lwz r11,60(r11)
	ctx.r11.u64 = REX_LOAD_U32(ctx.r11.u32 + 60);
	// mtctr r11
	ctx.ctr.u64 = ctx.r11.u64;
	// bctrl 
	ctx.lr = 0x8217A974;
	REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
	// lhz r9,8(r14)
	ctx.r9.u64 = REX_LOAD_U16(ctx.r14.u32 + 8);
	// lwz r11,8(r14)
	ctx.r11.u64 = REX_LOAD_U32(ctx.r14.u32 + 8);
	// lis r7,-32256
	ctx.r7.s64 = -2113929216;
	// lbz r5,8(r14)
	ctx.r5.u64 = REX_LOAD_U8(ctx.r14.u32 + 8);
	// clrlwi r3,r9,24
	ctx.r3.u64 = ctx.r9.u32 & 0xFF;
	// rlwinm r6,r11,24,24,31
	ctx.r6.u64 = __builtin_rotateleft64(ctx.r11.u32 | (ctx.r11.u64 << 32), 24) & 0xFF;
	// lwz r10,96(r1)
	ctx.r10.u64 = REX_LOAD_U32(ctx.r1.u32 + 96);
	// mr r9,r5
	ctx.r9.u64 = ctx.r5.u64;
	// lwz r8,404(r1)
	ctx.r8.u64 = REX_LOAD_U32(ctx.r1.u32 + 404);
	// mr r5,r3
	ctx.r5.u64 = ctx.r3.u64;
	// lwz r4,88(r1)
	ctx.r4.u64 = REX_LOAD_U32(ctx.r1.u32 + 88);
	// mr r3,r6
	ctx.r3.u64 = ctx.r6.u64;
	// std r9,96(r1)
	REX_STORE_U64(ctx.r1.u32 + 96, ctx.r9.u64);
	// lfd f13,96(r1)
	ctx.fpscr.disableFlushMode();
	ctx.f13.u64 = REX_LOAD_U64(ctx.r1.u32 + 96);
	// clrlwi r9,r11,24
	ctx.r9.u64 = ctx.r11.u32 & 0xFF;
	// std r3,96(r1)
	REX_STORE_U64(ctx.r1.u32 + 96, ctx.r3.u64);
	// lfd f11,96(r1)
	ctx.f11.u64 = REX_LOAD_U64(ctx.r1.u32 + 96);
	// std r5,88(r1)
	REX_STORE_U64(ctx.r1.u32 + 88, ctx.r5.u64);
	// lfd f12,88(r1)
	ctx.f12.u64 = REX_LOAD_U64(ctx.r1.u32 + 88);
	// std r9,96(r1)
	REX_STORE_U64(ctx.r1.u32 + 96, ctx.r9.u64);
	// lfd f10,96(r1)
	ctx.f10.u64 = REX_LOAD_U64(ctx.r1.u32 + 96);
	// fcfid f6,f13
	ctx.f6.f64 = double(ctx.f13.s64);
	// lfs f0,15364(r7)
	temp.u32 = REX_LOAD_U32(ctx.r7.u32 + 15364);
	ctx.f0.f64 = double(temp.f32);
	// fcfid f8,f11
	ctx.f8.f64 = double(ctx.f11.s64);
	// stw r28,17004(r4)
	REX_STORE_U32(ctx.r4.u32 + 17004, ctx.r28.u32);
	// fcfid f7,f12
	ctx.f7.f64 = double(ctx.f12.s64);
	// cmplwi cr6,r8,0
	ctx.cr6.compare<uint32_t>(ctx.r8.u32, 0, ctx.xer);
	// fcfid f9,f10
	ctx.f9.f64 = double(ctx.f10.s64);
	// stw r25,17008(r10)
	REX_STORE_U32(ctx.r10.u32 + 17008, ctx.r25.u32);
	// frsp f2,f6
	ctx.f2.f64 = double(float(ctx.f6.f64));
	// frsp f4,f8
	ctx.f4.f64 = double(float(ctx.f8.f64));
	// frsp f3,f7
	ctx.f3.f64 = double(float(ctx.f7.f64));
	// frsp f5,f9
	ctx.f5.f64 = double(float(ctx.f9.f64));
	// fmuls f11,f2,f0
	ctx.f11.f64 = double(float(ctx.f2.f64 * ctx.f0.f64));
	// stfs f11,124(r1)
	temp.f32 = float(ctx.f11.f64);
	REX_STORE_U32(ctx.r1.u32 + 124, temp.u32);
	// fmuls f13,f4,f0
	ctx.f13.f64 = double(float(ctx.f4.f64 * ctx.f0.f64));
	// stfs f13,116(r1)
	temp.f32 = float(ctx.f13.f64);
	REX_STORE_U32(ctx.r1.u32 + 116, temp.u32);
	// fmuls f12,f3,f0
	ctx.f12.f64 = double(float(ctx.f3.f64 * ctx.f0.f64));
	// stfs f12,112(r1)
	temp.f32 = float(ctx.f12.f64);
	REX_STORE_U32(ctx.r1.u32 + 112, temp.u32);
	// fmuls f1,f5,f0
	ctx.f1.f64 = double(float(ctx.f5.f64 * ctx.f0.f64));
	// stfs f1,120(r1)
	temp.f32 = float(ctx.f1.f64);
	REX_STORE_U32(ctx.r1.u32 + 120, temp.u32);
	// beq cr6,0x8217aa3c
	if (ctx.cr6.eq) goto loc_8217AA3C;
	// lbz r11,20(r8)
	ctx.r11.u64 = REX_LOAD_U8(ctx.r8.u32 + 20);
	// cmplwi cr6,r11,0
	ctx.cr6.compare<uint32_t>(ctx.r11.u32, 0, ctx.xer);
	// bne cr6,0x8217aa34
	if (!ctx.cr6.eq) goto loc_8217AA34;
	// lbz r11,21(r8)
	ctx.r11.u64 = REX_LOAD_U8(ctx.r8.u32 + 21);
	// cmplwi cr6,r11,0
	ctx.cr6.compare<uint32_t>(ctx.r11.u32, 0, ctx.xer);
	// beq cr6,0x8217aa3c
	if (ctx.cr6.eq) goto loc_8217AA3C;
//@ 0x8217AA34-0x8217AA88: tiling flags r4: 1 unless clear block +20 / +21 set; | 2 / | 4 by
//@ flags bits 2 / 3; clear Z f1 = 1 - z when [0x827D42AC] == 0x1A220197, else z.
loc_8217AA34:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217AA34);
	// mr r4,r15
	ctx.r4.u64 = ctx.r15.u64;
	// b 0x8217aa40
	goto loc_8217AA40;
loc_8217AA3C:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217AA3C);
	// li r4,1
	ctx.r4.s64 = 1;
loc_8217AA40:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217AA40);
	// lwz r11,296(r20)
	ctx.r11.u64 = REX_LOAD_U32(ctx.r20.u32 + 296);
	// rlwinm r10,r11,0,29,29
	ctx.r10.u64 = __builtin_rotateleft64(ctx.r11.u32 | (ctx.r11.u64 << 32), 0) & 0x4;
	// cmpwi cr6,r10,0
	ctx.cr6.compare<int32_t>(ctx.r10.s32, 0, ctx.xer);
	// beq cr6,0x8217aa54
	if (ctx.cr6.eq) goto loc_8217AA54;
	// ori r4,r4,2
	ctx.r4.u64 = ctx.r4.u64 | 2;
loc_8217AA54:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217AA54);
	// rlwinm r11,r11,0,28,28
	ctx.r11.u64 = __builtin_rotateleft64(ctx.r11.u32 | (ctx.r11.u64 << 32), 0) & 0x8;
	// cmpwi cr6,r11,0
	ctx.cr6.compare<int32_t>(ctx.r11.s32, 0, ctx.xer);
	// beq cr6,0x8217aa64
	if (ctx.cr6.eq) goto loc_8217AA64;
	// ori r4,r4,4
	ctx.r4.u64 = ctx.r4.u64 | 4;
loc_8217AA64:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217AA64);
	// lis r11,-32131
	ctx.r11.s64 = -2105737216;
	// lis r10,6690
	ctx.r10.s64 = 438435840;
	// ori r9,r10,407
	ctx.r9.u64 = ctx.r10.u64 | 407;
	// lwz r11,17068(r11)
	ctx.r11.u64 = REX_LOAD_U32(ctx.r11.u32 + 17068);
	// cmpw cr6,r11,r9
	ctx.cr6.compare<int32_t>(ctx.r11.s32, ctx.r9.s32, ctx.xer);
	// bne cr6,0x8217aa88
	if (!ctx.cr6.eq) goto loc_8217AA88;
	// lfs f0,0(r14)
	ctx.fpscr.disableFlushMode();
	temp.u32 = REX_LOAD_U32(ctx.r14.u32 + 0);
	ctx.f0.f64 = double(temp.f32);
	// fsubs f1,f31,f0
	ctx.f1.f64 = double(float(ctx.f31.f64 - ctx.f0.f64));
	// b 0x8217aa8c
	goto loc_8217AA8C;
loc_8217AA88:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217AA88);
	// lfs f1,0(r14)
	ctx.fpscr.disableFlushMode();
	temp.u32 = REX_LOAD_U32(ctx.r14.u32 + 0);
	ctx.f1.f64 = double(temp.f32);
//@ 0x8217AA8C-0x8217AAB8: the D3D tiling begin
//@ sub_8241BE78(device, flags, count, 0x82839258, r1+112, z, stencil), sub_82416540,
//@ epilogue.
loc_8217AA8C:
	rex::ppc::SetGuestProgramCounter(ctx, 0x8217AA8C);
	// mr r6,r20
	ctx.r6.u64 = ctx.r20.u64;
	// lwz r9,12(r14)
	ctx.r9.u64 = REX_LOAD_U32(ctx.r14.u32 + 12);
	// addi r7,r1,112
	ctx.r7.s64 = ctx.r1.s64 + 112;
	// lwz r5,-104(r16)
	ctx.r5.u64 = REX_LOAD_U32(ctx.r16.u32 + -104);
	// lwz r3,-28076(r29)
	ctx.r3.u64 = REX_LOAD_U32(ctx.r29.u32 + -28076);
	// bl 0x8241be78
	ctx.lr = 0x8217AAA4;
	sub_8241BE78(ctx, base);
	// addi r4,r1,128
	ctx.r4.s64 = ctx.r1.s64 + 128;
	// lwz r3,-28076(r29)
	ctx.r3.u64 = REX_LOAD_U32(ctx.r29.u32 + -28076);
	// bl 0x82416540
	ctx.lr = 0x8217AAB0;
	sub_82416540(ctx, base);
	// addi r1,r1,368
	ctx.r1.s64 = ctx.r1.s64 + 368;
	// lfd f31,-160(r1)
	ctx.fpscr.disableFlushMode();
	ctx.f31.u64 = REX_LOAD_U64(ctx.r1.u32 + -160);
	// b 0x823d9210
	__restgprlr_14(ctx, base);
	return;
// TRANSCRIPTION-END
}
// clang-format on
