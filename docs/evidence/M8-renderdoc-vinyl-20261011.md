# Vinyl capture and replay investigation

Retention update October18: twenty intermediate rd2-rd6 raw RDCs were deliberately
retired after owner authorization; derived reports/images and representative
original/corrected/clean/street raw remain. Historical raw paths below describe
the original investigations, not guaranteed current availability. See
[exact cleanup and recovery limits](M8-storage-cleanup-20261013.md).

The owner requested two private RenderDoc captures of the same car: in the
garage before opening Vinyl Editor, then inside the editor after its vinyl has
finished appearing. The first capture attempt used the wrong states and is
rejected for vinyl comparisons. The corrected route is validated visually and
both captures replay successfully. At 720p, identified car draws bind BC3
outside and RGBA8 inside, both 1024-square with nine mips. At 1440p, they bind
1024-square BC3 outside versus 2048-square RGBA8 inside. Within each pair,
the exact shader and recorded filtering/LOD fields match. Draw-time previews
confirm the visible coarse/fine difference in the 1440p atlases. The street
capture also contains the identical coarse atlas; the owner confirms the
symptom during driving. A corrected32bpp downscale reader now has a compiled
shader RED/GREEN regression and fine atlas content at the actual1440 car draw.
The clean SDK reproduces that content, but2160 navigation and normal-package
acceptance remain pending. M8-017 and KI-033 remain open; no complete fix is claimed.

## Capture identities and isolation

The diagnostic package is `private/rd1/build`. Its host SHA256 is
`A633302AAB18C450179978D517011F04F713C6CEE1A0DBA6529920BD5C2A5202`,
build manifest SHA256 is
`5BD294A4BB0D1C9585991D0732002C7560DCC996DCEA39302F285A33BF5F9C12`,
and signed ticket SHA256 is
`53DEF0DB42E6AAAC0861B2F3F4F9482FABC887ED75A02A5E69AD2D471C2D5DDF`.
It is not a promoted launcher capability identity; 1080p and 2160p correctly
fail its generic production capability checks. The initial experiment uses
720p; the later diagnostic-only 1440p captures run under a separately reviewed
resource supervisor, without production capability promotion.

Each run makes a fresh TEMP copy of the historical six-file
`a77101732ba666eab05f5a123db5949b/before-user` snapshot. Its receipt SHA256 is
`D682CB13F81E3035F0EFBB0B894AECDFB7093410A473045D15AEA4FD6A4B1665`.
The normal $1,000 editor-access purchase affects only that temporary copy.
MAIN, accepted l7/l8 packages and owner preferences are not test destinations.
Captures and extracted game resources stay private; nothing is uploaded.

Capture integration and network-listener containment are covered by the
[feasibility and bootstrap record](M8-renderdoc-feasibility-20261011.md).
The helper owns the launched process, bounds its lifetime, and closes after
two captures. An RDC spans multiple guest outputs, not the exact associated BMP.

## Rejected first pair

TEMP run `mcla-seeded-inspection-f98554f6dd546d3bf9bd8549b5cd9568`
completed 15 commands, seven guest BMPs and two RDCs, then normal close/exit 0
with no forced cleanup. Source, sentinel and seven MAIN/preferences hashes
were unchanged. Seven selected files are hash-preserved under
`private/evidence/M8-renderdoc-vinyl-20261011`.

The owner identified incorrect timing: the first image had already opened the
vinyl-access prompt; the second preceded progressive loading of the letters.
These captures establish capture engineering only, not the required visual pair
or a texture-quality conclusion. Retain them as rejected evidence.

## Corrected two-state route

`vinyl-pair-v2` retains the ten grounded menu commands. It captures after
command 8 plus eight seconds, before command 9 enters the editor. After command
10 confirms access, it waits twenty seconds for the second capture. There is
no command 11 or automatic replay of a failed run. Camera and RenderDoc helpers
each pass 906 shared-route checks plus 88 inherited checks.

The camera-only dry run
`mcla-seeded-inspection-4e3bee2a2d697d1ca05ba4df1ad92960` completed ten commands
and two images with normal exit and unchanged source/sentinel. Primary and
independent visual reviews accept the requested states: CUSTOMIZATION with
VINYL EDITOR highlighted before entry, then the open VINYL EDITOR with visible
Injen/Pirelli/NOS/Moser lettering. Log intervals are 8.310 and 20.220 seconds.
The second static image cannot by itself prove loading convergence. Opposite
camera sides, scale, perspective and reflections preclude a quantitative
whole-frame sharpness comparison.

The actual corrected rd1 run
`mcla-seeded-inspection-e2f3dbc6cc25652fb6d770c8d6639160` also completed ten
commands and two captures, normal close/exit 0, no forced cleanup, and unchanged
source/sentinel. All seven MAIN/preferences files retain their pre-test hashes.
Primary and independent visual reviews confirm the two requested menu states
and visible editor lettering. Seven selected files were copied and independently
hash-verified under
`private/evidence/M8-renderdoc-vinyl-20261011/pair-v2`.

| Capture | Bytes | Guest sequences | SHA256 |
| --- | ---: | --- | --- |
| Outside | 611736337 | 2325 to 2327 | `244A1E125E3B087BFE79484A2D15CE7CCB690BFDB85399A7DBF7427FC69EC089` |
| Editor | 628118457 | 2836 to 2838 | `A9BA778171B46A42D6A6DAF89EAF5BE28BECA7D6B6BD88487AC44CF975F713BB` |

The companion BMP hashes are `77B284A80F8E64CA370B6FEB24C1FDE6F6DA43FD56A99A69F61BD1EF0D5631E7`
and `0CA62C55582EF46E59C281FD978A230C52E6D17D95683D6F09CB2684D44CA050`.
The independent review also verifies the immutable seed and after-source
comparison copy against all six files/eight directories in the pinned receipt.
The existing host log still records hard-exit termination; supervisor exit 0
does not establish graceful SDK teardown.

## Replay environment failure

The pinned native C++17 replay helper passes 15 self-tests and a supervised
no-capture bootstrap. Its job has a 12 GiB memory limit and a 120-second replay
deadline; only owned processes are terminated. Input/DLL hashes, fresh output,
private environment paths and completion manifests are checked.

The first inventory of the rejected outside capture timed out before resource
inventory in supervisor root `mcla-replay-supervisor-21df305b41484378a7e1f041c9d266d4`.
The last RenderDoc message was creation of the D3D12 replay device. The observed
partial stack was insufficient to identify the responsible file or function.
The `.tmp` settings file was also present byte-for-byte in successful bootstrap;
its presence alone is not the cause of the timeout.

A smaller control removed RenderDoc and the capture entirely. In supervisor
root `mcla-replay-supervisor-9423dec1197d46bf8e37168ea2c0aace`, both Windows Known
Folder queries returned `0x80070003` (path not found). Exact RTX 5060 adapter
enumeration succeeded in 31 ms, but real D3D12 device creation did not return
within the 15-second owned-job limit. Thus this environment can reproduce the
device-initialization hang without RenderDoc; it is not evidence of a vinyl bug.

The next controlled change makes the private profile internally consistent:
precreate `profile/AppData/Roaming` and `profile/AppData/Local`, point APPDATA
and LOCALAPPDATA there. The device-control probe requires both actual Known
Folder results to match before loading graphics; replay relies on the corrected
supervisor environment, without repeating that explicit admission check.
No real Windows profile, registry setting, driver or
firewall is modified. If both paths resolve but device creation still hangs,
the layout change is insufficient and the next probe must inspect that narrower
initialization boundary rather than retrying full replay blindly.

This change passed nine pure folder-policy tests and the real control in
`mcla-replay-supervisor-b8ac400febe64f52b59bbcd19af6b000`. Both Known Folders
resolved to the intended private paths with HRESULT 0; device creation completed
at 391 ms and release at 422 ms. No driver or RenderDoc setting changed.
The coherent environment then passed replay bootstrap and both corrected RDC
inventories within the existing deadline. This fixes the diagnostic environment
boundary; it is not a game-rendering fix or proof of the driver's internal cause.

## Resource inspection

The outside and editor inventories contain 3,862 and 3,801 textures respectively.
Both completion manifests bind their capture/DLL hashes and all five inventory
files. Global pixel-shader usage reports only 32 textures, mainly SDK render
targets; ordinary guest textures cannot be excluded merely because that table
has no usage row. RenderDoc's normal automatic route uses per-draw bindless
feedback for descriptor selection. `SetFrameEvent(draw, true)` already triggers this feedback;
`GetDescriptorAccess()` then reads it. Empty feedback does not prove no texture
was used. [Pinned controller](https://github.com/baldurk/renderdoc/blob/v1.45/renderdoc/replay/replay_controller.cpp#L62),
[D3D12 feedback](https://github.com/baldurk/renderdoc/blob/v1.45/renderdoc/driver/d3d12/d3d12_shader_feedback.cpp#L1207).

Bounded mip-0 previews identify these contents. Resource IDs below are local to
their capture, not an identity guarantee across captures.

| Capture and resource | Dimensions | Stored mips | Identifiable contents |
| --- | --- | ---: | --- |
| Outside 11282 | 1024 by 1024, BC3 | 9 | Combined Injen, Moser, NOS and stripe atlas |
| Outside 9035 / 9097 | 1024 by 1024, typeless RGBA8 | 1 / 9 | Similar packed vinyl layout |
| Editor 20540 | 512 by 512, BC3 | 8 | Individual Injen logo |
| Editor 20497 | 1024 by 256, BC3 | 7 | Individual Moser logo |
| Editor 20577 / 20801 | 512 by 512, BC3 | 8 | Individual NOS logos |
| Editor 20219 and related resources | 1024 by 256, BC3 | 7 | White stripe masks with varying alpha |

Primary and independent visual reviews agree. Outside resources 9038 through
9056 have blank mip-0 previews; this says nothing about their other mip levels.
Editor 20270 and 20271 are a door and license plate, not vinyl. Typeless previews
use an explicit UNorm viewing convention; channel/swizzle differences prevent
color-equivalence claims against the typed BC3 texture.

`outside-preview-2` and `editor-preview-1` have complete, independently verified
manifests and 61 native-size PNGs. The contact sheets are resampled navigation
aids, not sharpness measurements. The earlier `outside-preview-1` failed and
contains no accepted previews; its selected set included an unsupported float
texture. Rejected output remains preserved.

The editor also retains the combined atlas. Its resource 11282 mip-0 PNG is
byte-identical to the outside preview, SHA256
`03F53430B82E7A69495595CC0A9B9021BB989BCC727221F490A26C1512D20AA4`.
This is a content comparison, not an assumption based on matching IDs, and does
not establish that the editor samples that atlas. The individual logos occupy
their own textures; the combined atlas packs the motifs into narrow regions.
Texture dimensions alone therefore do not establish per-logo texel density,
selected mip level, a renderer defect, or a fix.

## Draw binding inspection

The replay helper now has 83 passing pure checks. Independent source review
accepts bounded previews and draw observations; all raw textures and logs remain
private. The supervisor retains owned-job limits and sealed output validation.

Outside event 28347 is an actual indexed draw with 21,777 indices. It is a
candidate, not yet an identified car draw. The initial binding query completed
but returned no pixel-shader image/sampler accesses. The next instrumented query
in `outside-bindings-28347-details` confirms a pixel shader and reflection
(shader 13433, one read-only resource array and one sampler array). All four
pixel-stage access records describe constant buffers, not textures. Root
parameter 3 binds the pixel descriptor-index buffer at b4, space 0; root tables
expose unbounded texture arrays. Empty automatic feedback cannot exclude these
textures. The log exceeded the 1 MiB snapshot cap and is explicitly marked
`CAP_EXCEEDED`, not accepted as an empty error log.

The bounded descriptor-index extension passes 103 pure checks, PowerShell
parsing, ast-grep scan and three rule tests. Independent source review accepts
the exact reflected read, checked descriptor offsets, mixed-lane labels, capped
log tail and exact-shader native disassembly. It reads at most 1 KiB of the named
pixel descriptor-index constant buffer, never its entire remaining allocation.

`outside-bindings-28347-candidates` completes with a 48-byte, 12-word read.
Independent inspection of the exact captured PS disassembly distinguishes its
sampler words from its texture words. Its possible texture operands resolve to
11206, 2892, 2893 or null; the mixed-word interpretations of sampler entries are
not texture operands. The twelve sample instructions are `sample_d`; branch
execution and visible-fragment contribution are not established. None of these
operands is the identified atlas. The preserved log tail contains repetitive
custom-data-class warnings, but no explicit feedback-failure message; its first
990,283 bytes are omitted and this is not a successful-feedback claim.

`outside-draw28347-textures` fails the existing preview format guard before
publishing images: 2892 and 2893 are 16-bit float textures outside that mode's
allowlist. Preserve the failure; do not treat it as a graphics failure or relax
the vinyl-preview interpretation implicitly.

A second selected draw, 29615 with 36,792 indices, also completes its bounded
96-byte candidate query in `outside-bindings-29615`. Its candidate list does not
contain the identified atlases. Index count has not identified a car draw.
Next is an explicitly labelled color-target preview to locate an actual car
pixel before querying its draw history. No heap sweep, game rerun, SDK graphics
change or renderer hypothesis follows from these observations.

## Color target and pixel selection

The separate target-preview mode passes 115 pure checks and PowerShell parsing;
independent review accepts its narrow native RGBA16Float, single-slice, mip-0,
four-sample color-target admission. It saves an explicitly labelled average
resolve clamped to 0 through 1 for viewing. This does not change the ordinary
vinyl-preview format allowlist or establish an individual sample's color.

`outside-target7542` completes at final event 34542. Its image is partly
overwritten, so it is unsuitable for selecting most of the car. The usage table
shows repeated clears and render/resolve passes on the same target. Selecting
the actual resolve-dispatch event 25850 instead yields the complete upper car
and vinyl band in `outside-target7542-middle`. Target 7542 is 1280 by 512,
**one** array slice and four MSAA samples. Both manifests verify.

Independent visual and seven-artifact integrity review accepts native coordinate
(335, 157) within the door vinyl. An average-resolved preview can combine four
samples; sample 0 alone may not represent them all.

The one-pixel query completes in `outside-vinyl-pixel335-157`: 2,431 admitted
usages and 30 history rows. After the last clear at 20801, draw 21355, primitive
627, is the only passing draw candidate through event 25850. Rejected fragments
and direct-write flags remain explicit. Independent review verifies all eight
artifacts and all history/action correspondences. The helper passes 140 pure
checks, PowerShell parsing, ast-grep scan and three rule tests. MAIN's six files
and owner preferences are rehashed unchanged after this query.

The resulting `outside-vinyl-draw21355` has actual pixel-shader descriptor
feedback, not just candidate interpretations. It reports the identified atlas
11282 at bindless index 4915. The exact PS 11556 disassembly pairs this operand
with sampler 1 at `sample_d` instruction 418 (the signed alternative at 422
resolves to null). Its view exposes mip 0 and nine mip levels, slice 0/count 1,
with MinLODClamp 0. Sampler 1 is anisotropic, maximum anisotropy 4, MinLOD 0,
MaxLOD approximately FLT_MAX and mip bias 0. Independent review verifies all
15 artifacts and the static operand/sampler pairing. This establishes a
draw-level association with the atlas, not the chosen mip or branch for that
particular pixel, nor the root cause of coarse rendering.

For the editor, resource 7542 is separately admitted and previewed at its first
captured-frame resolve event 22735 in `editor-target7542-middle`. It visibly
contains the car and door logo from the opposite side. Independent review
accepts point (746, 116); correspondence is semantic, not a same-camera pixel
comparison. Its history query admits 1,929 usages and returns 31 rows. After
the last clear at 18431, draws 18488 and 18935 pass; the latter is the final
passing draw at the selected sample, primitive 670. All eight artifacts and
history/action correspondences independently verify.

## Actual atlas bindings and comparison

`editor-vinyl-draw18935` and `outside-vinyl-draw21355` identify corresponding
car shaders, with 15 sealed artifacts each independently verified. Both use
PS 11556, VS 11553 and pipeline 13323 within their captures. More importantly,
their complete pixel-shader disassemblies have identical SHA256
`F9AFB9B7E198E1DA61E6D0826DB5F78124BB7F5D0BCDC992224D034C423F1FFF`.

| Property | Outside draw 21355 | Editor draw 18935 |
| --- | --- | --- |
| Actual PS feedback atlas | Resource 11282, descriptor 4915 | Resource 9097, descriptor 3650 |
| Native representation | BC3 UNorm | RGBA8 typeless |
| Dimensions and stored levels | 1024 by 1024, nine mips | 1024 by 1024, nine mips |
| View | Mip 0, nine levels, clamp 0, slice 0/count 1 | Same |
| Static sampler pairing | Sampler 1, anisotropy 4, bias 0, MinLOD 0, MaxLOD FLT_MAX | Same |
| DXBC operand | CB3[2].x, sample_d at 418 | Same |

The signed alternative at instruction 422 resolves to null in both. This is
draw-level descriptor feedback and static pairing, not proof of that branch's
execution or chosen mip at the inspected pixel. The individual logo textures
listed earlier are present in the editor capture, but are not the bound car
atlas in this draw.

`outside-bound-atlas` and `editor-bound-atlas` save the bound resources' native
mip 0 at those exact draws. Both eight-artifact manifests and 1024 by 1024 PNG
dimensions independently verify. Visible channel differences between the
typeless UNorm preview and typed atlas remain uninterpreted; compare neutral/
alpha edges, not raw RGB color equivalence. The recorded sampler fields do not
include address, border or comparison state; complete sampler identity is not
established. Independent review verifies 62 sealed artifacts across both draw
queries, histories and exact-draw previews.

Independent exploratory alpha-edge measurements remain INCONCLUSIVE as a
coarse-vinyl oracle. The complete alpha images differ at 3.64% of pixels, mean
absolute difference 0.337/255. On the leftmost rising edge within x 0–199,
y 200–439, the 50% contour residual RMS is 1.306/1.296 texels and 10–90%
transition-width p90 is 2.192/2.058 texels (outside/editor). A plateau metric
appears to separate at one threshold, but nearly collapses under a 60%
threshold and nearby y 180–399 window: 0.374/0.370. It is not accepted as a
regression gate. Same-layout mip-0 geometry removes the camera confound without
establishing the actual sampled footprint or explaining screen-space coarseness.

No renderer hypothesis, code change, root cause or graphics PASS follows merely
from the format difference. The next diagnostic is a bounded inspection of the
executed atlas-sampling operands, subject to the replay debugger's limitations.

## Exploratory pixel debugging

The [pinned API contract](M8-renderdoc-pixel-debug-contract-20261011.md) documents
fragment-selection fallback, dynamic-sampler uncertainty and sampling fallback.
This mode collects interpreter observations only, not original execution or
hardware LOD. Source review GO, 189 pure checks, PowerShell parsing and AST
scan/three rule tests pass before execution.

The first canonical outside request uses draw 21355, point (335,157), sample 0
and requested primitive 627. An earlier forward-slash path spelling was rejected
before process creation or output; it is not a replay attempt. The admitted run
in supervisor `mcla-replay-supervisor-5adfaa85c57c450b9466fdafcb382487` fails its
numeric-variable shape guard after writing trace inputs. Preserve
`outside-pixel-debug-21355`, including FAILURE.tsv and bounded log snapshot;
there is no COMPLETE or accepted sampling result. No game launched or native
process remains. The generic error does not identify the rejected variable, so
the next diagnostic adds bounded shape metadata without weakening the guard.

The metadata-only diagnostic passes 198 pure checks and preserves a second
failure in `outside-pixel-debug-21355-metadata`, supervisor
`mcla-replay-supervisor-fac212f778eb42dea7ce18fbd29c5fde`. It identifies the first
initial-state change: after value `r0`, type Unknown (255), one row/four columns,
no members. This matches RenderDoc's documented implementation of raw DXBC
temporary registers, not an arbitrary pointer or resource value.
[makeReg](https://github.com/baldurk/renderdoc/blob/v1.45/renderdoc/driver/shaders/dxbc/dxbc_bytecode.cpp#L28),
[register setup](https://github.com/baldurk/renderdoc/blob/v1.45/renderdoc/driver/shaders/dxbc/dxbc_bytecode.cpp#L676).
The helper's numeric-only admission is therefore too narrow for this observed
legal representation. A narrow correction must distinguish present canonical
typeless rN/oN vectors from genuinely absent empty Unknown values, leaving
containers, unnamed vectors and resource-reference admission unchanged.

The typeless-register correction passes 221 pure checks and independent narrow
review, retaining type 255 and raw bits. However,
`outside-pixel-debug-21355-typeless` still fails bounded completion in supervisor
`mcla-replay-supervisor-a8fcd47c10af460493fc30761a15e978`. Its retained log tail
contains 260 matching interpreter errors: `Didn't find matching case or default:
for switch(0)!`. That is an actual replay-debugger failure, not evidence that
the game's shader failed. No trace is accepted, no larger budget or repeat is
planned. The follow-up failure-prefix metadata source will be pure-tested only.

## Final presentation chain

The identified atlas bindings belong to intermediate car draws. Target 7542 is
subsequently reused; its contribution to a final pixel and the absence of later
vinyl overlays have not been established. Independent review confirms this
limitation. Do not describe the identified atlas as the only final vinyl source.

The editor's selected captured Present at 30765 displays resource 308, a
1600 by 900 BGRA8 backbuffer. `editor-first-present` completes and visibly shows
the settled VINYL EDITOR state. Its sole recorded draw writer, 30761, is queried
in `editor-present-draw30761`: actual PS feedback binds resource 563. PS 282 is
a simple position-mapped `sample_l` at mip 0, rather than a vinyl-specific draw.

`editor-present-source563` extracts that exact source at draw 30761. It is a
1280 by 720 RGB10A2 UNorm texture and visually contains the complete editor image.
All three replay operations pass supervised output/hash verification. They do
not yet connect intermediate target 7542 to the final vinyl pixels. Resource
563's recorded writer is compute dispatch 30742. Independent review verifies
all 32 artifacts across these three sets and the narrow presentation chain.

The reviewed `dispatch-bindings` extension passes 240 pure checks, builds and
parses successfully. Binary SHA256 is
`5AFCD35771B761372871F25AFEC9FCBB9CDE4A6033DE97DCA4EEA878DDABF8AD`.
`editor-dispatch30742` completes: CS feedback reads texture 514 and buffer 441,
and writes 563. Texture 514 is 1280 by 720 RGBA8 typeless; its recorded writer
is CopyTextureRegion 30734. `editor-dispatch30732` also completes: it reads
shared buffer 319 (512 MiB view) and writes buffer 515 (3,686,400-byte view).
Adjacency alone did not establish that 515 was the intervening copy's source.
The subsequent reviewed `copy-link` mode passes 258 pure checks; binary SHA256
`08BBB6AED1B3E25BB9F79E87849625DC056734D0E5A571347DF9C387A8106B76`.
`editor-copy30734` completes and identifies source buffer 515, destination 514.
The source is a 16 MiB buffer with 612 recorded usages, 272 at or before the
selected copy. The last prior compute write is dispatch 30732. Action metadata
does not describe buffer footprint offsets or copy rectangles, so this is a
resource chain, not proof of full-surface or exact pixel-byte correspondence.
Neither query dumps
buffer bytes or uses the failed pixel interpreter.

`outside-first-present` previews the selected Present 34542/backbuffer 308 and
visibly confirms the garage customization menu before editor entry. The directory
name is historical shorthand: an opening partial Present at 333 also exists.
Do not interpret these selected-present filenames as literal first-event claims.

## Gameplay acceptance target

The owner confirms the desired outcome is sharp vinyl during gameplay. The
garage provides the controlled coarse/fine transition of the same decal.
The owner explicitly confirms the same coarse appearance during actual driving;
no additional owner reproduction is required to establish that coverage. The
garage pair is sufficient for controlled diagnosis, with street captures as
supplemental resource evidence, not a separate new acceptance burden.
A separate parked free-roam RDC uses the visually reviewed first-START route
on an immutable seed copy. Its legacy protocol names do not identify the scene;
the actual image shows stepped side-vinyl edges from an idle camera.

Higher-scale capture uses a diagnostic-only owned-job memory limit and
sampled disk/free-space watchdog. Existing 720p captures remain valid for their
recorded states but do not establish high-scale behavior. No normal package,
owner save, SDK graphics setting or renderer implementation changes follow.

## Corrected pair at 1440p

The resource-contained run is retained at
`private/rdc/c-232212a9e3c84ba3a610196e081a1177`, with inner directory
`t/mcla-seeded-inspection-557169e79e9bb59f9a49d5a45169798a`.
It completes the same ten commands and two captures in 159,077 ms, with
2,246,260,859 bytes at the peak sampled tree size. Native result records exit 0,
normal close, no forced cleanup, unchanged source and sentinel. MAIN's seven
file hashes are independently rechecked by the primary before and after and
remain identical. The SDK hard-exit log still prevents a graceful-teardown claim.

| Artifact in the inner directory | Bytes | SHA256 |
| --- | --- | --- |
| renderdoc/mcla-outside_capture.rdc | 1108279350 | 96AC647EEA4625744B2977EC654C62B1B16A580CFDF8024B3D490CADA95E8419 |
| renderdoc/mcla-editor_capture.rdc | 1036487124 | C57F6196C6B91414BD59945AB5EC211EB3B28E34F947E29A0E2516C64DDC370B |
| user/mcla-garage-lifecycle-garage-main-before.bmp | 14745654 | C90E90DE3F4DA3F6186F5313AB4975B96AA7906A6716073A230943B705146988 |
| user/mcla-garage-lifecycle-showroom-purchase-confirmed.bmp | 14745654 | 425F07FE8A9ECA12835E6801A81BD32AA6E042625A168DC6BDFA0CD1C07C1126 |
| result.txt | 1130 | 73123153F26B47D896876E32ED88722147280E29F412E536E9180E87A35C8E81 |
| mcla.log | 20599 | 76A81B9360FEF9509C48E68738FFB42EB8EF2BFA83416F86DAADF482AA44255B |

Both 2560 by 1440 companion images receive independent visual acceptance for
the intended states: the customization menu before entry shows coarse steps,
the editor menu after access shows finer edges. Views remain opposite sides
and different poses. Independent integrity review verifies the four image/RDC
hashes, all six original and verification-copy seed files, exact directory/file
membership, and all forty source/guest press/release records. Outside capture
starts 8.347 seconds after command 8 and before command 9; editor capture starts
20.334 seconds after command 10. RDC guest spans are 2101–2103 and 2568–2570;
the companion BMPs are later outputs 2112 and 2579, not those exact frames.

Both replay inventories complete in `evidence/M8-renderdoc-vinyl-20261011/pair-1440`.
The outside inventory has one 1024-square nine-mip BC3 candidate, resource 11066.
The editor contains that resource plus a 2048-square nine-mip RGBA8 typeless
candidate, 19205. Both mip0 previews complete: they visibly contain the same
Injen/Moser/NOS vinyl layout, with coarse steps in 11066 and finer edges in
19205. Editor's cached 11066 mip0 PNG is byte-identical to outside's, SHA256
`83EA8EC01D4786D31B8068FC1D99BF92427ECD45188CE845629AA90F284C8BA3`.
Resource presence and previews alone are not actual draw binding; the following
draw-level results establish that separate link, without a cause or fix claim.
Independent review verifies all eighteen sealed preview artifacts. The layout
corresponds, but the badges also differ in red/blue color: these are not identical
pixel payloads at different dimensions.

Draw-level identification independently verifies sixty sealed artifacts and
86 history/action correspondences. Target 7516 is a 2560 by 1024 RGBA16Float
four-sample intermediate surface. Outside point (670,314), sample0, has only
draw21985/primitive627 passing after clear21396 through event26544. Editor
point (1492,232) has draw34627/primitive670 as the last passing draw after
clear34086 through38490, with an earlier passing draw34150. Both points visibly
lie on door vinyl. They correspond semantically, not as equal-camera pixels.

Actual PS feedback binds atlas11066/index5932 outside, atlas19205/index2370 in
the editor. Thus the identified draws differ in native atlas dimensions and
format: 1024-square BC3 versus 2048-square RGBA8 typeless, nine stored mips each.
Both exact PS disassemblies hash to
`0DFA544EBE5749120C7105F8347471B8CBC40062B94D1CA980EF70D0151048C5`.
Static pairing uses sampler1 from CB3[1].w and atlas CB3[2].x at instruction434;
the signed alternative at438 resolves to null. Recorded filter, mip range and
LOD fields agree, but full sampler identity and actual hardware LOD do not follow.

Exact-draw previews in `outside-bound-atlas` and `editor-bound-atlas` complete
and match the previously inspected Present-time PNGs byte-for-byte, SHA83EA8EC0
and F3889B43 respectively. The intermediate-to-final contribution limit remains.

## Parked world capture

A manual 1440p run in `private/rdc/c-6fe3fcd2d5dc4b8bb4c3fe70d358624d`, inner
`t/mcla-seeded-inspection-d8b1641520f04c5cf5f02666d755575f`, captures one world
view after one explicitly requested START. All four source/guest press/release
records match. Capture starts 70.797 seconds after the control PASS, so the
companion image shows the parked car from an idle rear/side camera, with no HUD.
The side's light vinyl edges are visibly stepped, but this is not active driving,
a controlled fixed pose or proof of quality across gameplay conditions.

The legacy `outside` filename and `garage-main-before` protocol slot do not
identify this scene: it is on the street. The RDC contains 1,222,309,838 bytes,
guest outputs 3103–3105, with later companion output 3115. Normal close exits
without forced cleanup; source/sentinel and MAIN's seven hashes remain intact.
Independent integrity review accepts the scene classification, all twelve
original/verification-copy seed file hashes and exact directory membership.
RDC SHA256 is `51BDF0DEC663F27A262DAFFE325C4DC732E1A21E7812285C388A6A04DBEB88FC`;
companion BMP SHA256 is
`29957821D4CE90C77CD8DE51D52D1C0EF166E76C421DAE65198E0D37D91B3E8A`.
The supervisor completes in 198,847 ms, peak sampled tree 1,308,693,315 bytes.
Inventory and candidate atlas preview complete. Resource14183 at selected
Present22915 is 1024-square BC3 with nine mips; its mip0 PNG has the same
SHA83EA8EC0 as the garage outside atlas. This establishes byte-identical exported
candidate content, not actual street-draw binding. The SDK hard-exit caveat applies.

The matching 2560 by 1024 RGBA16Float four-sample street target11240 has no
recorded usage rows in the inventory. That missing linkage is not proof of
non-use or an admissible zero-cost history query; no street draw is identified.

## Narrow atlas contour feedback

`scripts/mcla_vinyl_atlas_edge_probe.py` freezes the manually identified rising
outer alpha contour of the right slanted stripe. Three shifted row ranges and
five alpha thresholds measure straight-line residual and large step density in
1024-equivalent texels. It reads native pixels without resampling. Hash, PNG
layout, contrast, local crossing uniqueness and contour geometry are guarded.
New sources need explicit byte identity and manual semantic admission.

Independent review found an actual false FINE: vertical Gaussian blur of a
recognized coarse synthetic staircase. The regression ran RED before adding a
FINE-specific transition-width guard. Fourteen tests now pass independently and
under the primary, including coarse and smooth controls at both dimensions,
blur, flat/ambiguous/low-contrast inputs and source admission. The provisional
width allowance is 0.7 plus one native pixel in normalized units. This is not a
universal blur detector. Crossing uniqueness is local within five texels; other
glyph edges exist in the corridor, so outer-edge identity remains manual.

Probe SHA256 `4CDED92C14DAF761140B2E860CD78BD4BD4BEAECFCCDD1D0F8F03A792675EAC7`;
tests `DD0DF5780BEC5B2F9080DE16F97F73034B6AD2A61B7487F38929DDECB211077F`.

```powershell
& $python -B -m unittest discover -s scripts -p test_mcla_vinyl_atlas_edge_probe.py -v
& $python -B scripts/mcla_vinyl_atlas_edge_probe.py private/evidence/M8-renderdoc-vinyl-20261011/pair-1440/outside-bound-atlas/texture-11066-mip0.png
```

The second command actually returns exit1, `ATLAS_EDGE_COARSE`. Primary runs each
source twice with byte-identical JSON. Two runs take 474/630/460 ms respectively.

| Reviewed atlas | Verdict | Residual range across fifteen variations | Width p90 maximum |
| --- | --- | --- | --- |
| Outside1440, SHA83EA8EC0 | COARSE, exit1 | 0.452182–0.460903 | 2.455850 |
| Editor1440, SHAF3889B43 | FINE, exit0 | 0.007295–0.033805 | 0.799107 |
| Outside720, SHA03F53430 | FINE, exit0 | 0.091651–0.121608 | 1.594829 |

This is a minimized, fast red-capable signal for the coarse contour already in
the exact bound1440 atlas. The reviewer accepts that narrow engineering scope,
not whole-frame or gameplay quality. A scene-level fix still needs a fresh
original-route comparison, and other mip levels or visible defects are not
covered. Existing earlier whole-frame/luma metrics remain inconclusive.

The next ranked hypotheses concern where the contour first degrades:

1. Scaled render-target downsample/readback: the uncompressed source is smooth,
   but guest-visible output is coarse before compression.
2. Title baking/compression: uncompressed input remains smooth through readback,
   and coarse steps first appear in the stored BC3 blocks.
3. Texture upload/decode mapping: identical guest BC3 blocks produce different
   native atlas contents at the two scales.

Each needs a boundary witness, not a source-code plausibility claim. No renderer
or SDK fix is applied. Native texture-byte extraction first checks that the
observed coarse content is not merely a preview conversion artifact.

## Raw BC3 content and readback experiment

Exact-draw mip0 extraction completes for the outside atlases. Each raw
subresource is 1,048,576 bytes, matching a 1024-square BC3 surface:

| Source | Raw SHA256 |
| --- | --- |
| 1440p draw21985, resource11066 | 936EA86F212FD0D519E90CE3330845C6869F01657F7C4B45F6333C95290D3A5D |
| 720p draw21355, resource11282 | F2E5818F1B97189CAB9B45065A5A4A0AB1F7F2615B13D4AC64E8270D658B8722 |

The extracts are retained in `pair-1440/outside-bound-bc3-raw` and
`pair-v2/outside-bound-bc3-raw`; independent integrity review verifies nine
sealed artifacts in each. Independent alpha decoding, following the local
FFmpeg BC3 implementation, preserves COARSE at1440 and FINE at720 with both
floor and nearest interpolation. Residual ranges are approximately
0.45048–0.45959 and 0.08659–0.12159. The decoded alpha differs from the PNG
export by up to seven levels, so exact decoder equivalence is not established.
The narrow result is that coarse steps are already encoded in host BC3 data,
not introduced solely by preview export. Guest-source identity is still open.

The actual SDK source is `private/sdk20s`. Its readback downscale shader
`src/graphics/shaders/resolve_downscale.cs.hlsl` selects a single subpixel,
not an average. The existing `readback_resolve_half_pixel_offset` flag selects
the corner or center of a scaled block: (0,0) versus (1,1) at2x. A matched
1440p corner/center experiment will test whether this sampling phase influences
the identified contour. An unchanged result cannot exclude readback until the
atlas-producing operation is linked to that path.

Diagnostic successor rd2 adds registered-runtime getter attestation for this
flag, `readback_resolve=fast`, and equal draw scales. Observations precede
navigation and bracket each capture; they do not prove continuous invariance
or execution of a particular resolve. The strict helper accepts center only
at1440. Independent review rejected prefix-only capture completion parsing;
canonical numeric payload validation and a post-capture getter check resolve
that review blocker. Final source review is GO; both runtime arms complete below.
No SDK renderer implementation is changed. Both arms require the same new host,
fresh isolated copies of the same seed, the same ten-command route and a new
signed diagnostic package. Existing rd1, l7, l8 and MAIN remain unchanged.

Both normal and diagnostic host builds succeed. Runtime-policy tests pass172,
the hardened RenderDoc helper1393 plus88, and ordinary/camera helpers1389 plus88
each. Capture-wrapper policy tests pass46; ast-grep scan and three rule tests
pass. These are engineering gates, not the experimental graphics result.

| rd2 artifact | SHA256 |
| --- | --- |
| Host | 348D39170D6ED5A87AFDF074BF219B425370A725F0A4591F22ED6E9D5B5B2ED7 |
| Build manifest | 537C8890D49B46BB1ED232C9A24E7F649630CD2B96CF20714BC75D5006C7F85F |
| Ticket | B6B145F089E127D6837C3D54CF4BE3D8E0DCD55BAA793CF0AAF22244681B1F16 |
| Staging receipt | DAD0CB0631880897E1D7DD01C8740248A0D38B1198758850A374093F3F6DAE71 |
| Capture helper | 647BA068ACA4FA3D998C1E9AD99900F7123602741C88C83A4AABE44B5039746A |
| Capture supervisor | 98A471E1DD9DB317D870CA8914663C5070AE071A61D930A42EB306F077C67D5A |
| Job fixture runner | 9779B21C8106E3AA43E93857F6865F0F8028A8452162168D8C5D1DDB66D2F543 |

Ticket creation1791730804 and expiry1792940404 bind the fresh host. Native
offline signature admission and production build/game verification pass.
Independent staging review verifies all17 entries and exact membership; only
host and ticket payloads differ from rd1, with the other14 receipted files
identical. Manifest and receipt change accordingly. The unchanged no-game job
fixture passes again under the final supervisor in
`private/rdc/j-64084303dcd540e69f59de3fc20a7914`, taking463ms. Normal exit,
forced descendant cleanup, sibling isolation, failed startup and final zero
owned-process counts are verified. The fixture proves containment, not graphics.

## Corner and center sampling results

Both rd2 arms use the same host, unchanged SDK graphics DLL, immutable seed and
ten-command route at1440p. The only requested setting difference is the
readback sample selection. Registered getters report corner0 or center1,
readback fast and scales2x2 before navigation and around both captures.

| Arm | Supervisor under private/rdc | Inner suffix | Duration ms | Peak sampled bytes |
| --- | --- | --- | --- | --- |
| Corner | c-967b698418f94f7cb4e77b3f429af5ce | a86244e4204767dbace866c716b7a20d | 160983 | 2213304075 |
| Center | c-20b4ecf091584032b4963186d9d24e3b | 861cdbd9042a276d50b7be8ffeadb238 | 159428 | 2241854863 |

Each inner directory is `t/mcla-seeded-inspection-<suffix>`. Both runs complete
forty matching input acknowledgements, two captures and normal close/exit0
without forced cleanup. Seed/sentinel and all seven MAIN/preferences hashes
remain unchanged. Independent visual and integrity reviews accept the intended
states: coarse vinyl before editor entry and finer vinyl after the access wait.
The SDK hard-exit caveat and companion-frame/pose differences still apply.

| RDC | Bytes | SHA256 |
| --- | --- | --- |
| Corner outside | 1093980532 | B8709AB50AF6F5D3EE0EDFCA494F59258615A23122F48929FB830E91A97A2C2A |
| Corner editor | 1017369130 | 45C03694C783DD61EF706959DADF68C6218A5AC23C5A29DB846E0A686280DDE3 |
| Center outside | 1108111302 | 5758C1D1A7A63C5451192417079BD47F299FF95959B63EE7EF74B8BA0F298B90 |
| Center editor | 1027847032 | 4423E560D0269BC7A37F3B732EB6CECA58CD54B6452C7EE98EC7437197CF47D0 |

Both outside inventories and candidate previews complete and have independent
integrity acceptance. Corner atlas11699 is byte-identical to the prior1440
outside PNG, SHA83EA8EC0. Center atlas11258 has SHA256
`087FADEFA3FFEDEC1C09BD0FAA2A21E0EF3A77BE2977B072FF5EB435C7166DFB`.
Both are1024-square BC3 with nine mips. Manual semantic review admits the same
right-stripe contour. Center remains COARSE: fifteen variations give residuals
0.452314–0.459994 and maximum transition width2.453839, without a guard failure.
The two images differ in55,392 alpha pixels and102,212 RGBA pixels; those counts
establish changed contents, not improved quality.

Draw-level replays select point(670,314), sample0, on the visible door vinyl.
Corner target7982 has draw10311/primitive627 as the last passing draw after
clear9619 through14950. Center target7572 has draw2135/primitive627 after
clear1449 through6756. Both targets are2560x1024 RGBA16Float, four samples.
Actual PS feedback includes corner11699/index6123 and center11258/index5874.
Exact-draw previews match their respective Present-time atlas PNGs byte-for-byte.
The paired shader CONTENT reports the same shader hash340050f3-6a827e7f-1deb6ec5-760e3f47;
whole disassembly files differ because their headers include capture-local IDs.
Independent review verifies76 sealed artifacts across eight directories and
accepts both final draw links. Both disassembly CONTENT bodies are identical
to prior1440 outside:47,309 bytes, SHA256
`5D3AD1514D352F579A2F9598754EBE276F52A2A39CCD9DD4562F9B3CF6FA3B92`.
Histories concern sample0; target previews average all four MSAA samples.

This sampling-phase change is not a fix: the narrow encoded contour and visible
outside symptom remain coarse. It also does not exclude the wider readback
hypothesis, because the atlas-producing resolve has not been linked to this flag.
Intermediate car-draw binding is not final-surface contribution or chosen-LOD proof.
No package is promoted and no owner driving reproduction is requested again.

## Next boundary witness

The next isolated SDK diagnostic will name only shape-matched atlas resources
and record their exact guest keys and bounded load metadata. Actual PS feedback
ResourceID -> resource name -> witness ordinal -> guest key must form a unique
chain before selecting any guest address. Shape or pointer coincidence is not
sufficient. The probe is compile-time and runtime default-off, with no pixel,
shader, resolve, upload or save changes. Source/build/output/install directories
must be separate from sdk20s/sdk20b/sdk20o/sdk20install-unpublished.

CPU bytes are deliberately not part of this first witness. Reading RAM at the
load call is not proof of GPU input: shared memory may already be resident or
GPU-written. Any subsequent upload-byte witness must cover the exact selected
range and generation, or remain inconclusive. The existing three ranked
boundary hypotheses remain open.

The separate source snapshot is `private/sdk-atlas-s`; its fresh build/output/
install paths are `sdk-atlas-b`, `sdk-atlas-o`, and `sdk-atlas-install`. All20,113
non-Git source files compare byte-for-byte with the actual sdk20s working tree,
including existing libmspack changes, before instrumentation. Baseline manifest
SHA256 is `2CD78BF81F28EDF9DFAD2ADDA4553719ACB7F558968D0D3798D1C2FA55EBD97B`.
Copied Git metadata preserves HEAD5dd58f894bf34b9ea85e59d3903c7f0e8044d853 and
version0.20.0.0. No accepted source/build/install directory is an output target.

Independent policy and SDK-integration source reviews are GO. The pure policy
passes1,403 checks, including disabled no-ops, host-shape filtering, never-reused
IDs, generation order, reserved begin/queued record capacity and sticky failure.
Caps are32 resource creations,128 combined begin/queued load records and128
descriptor records. Queue completion means recorded GPU commands, not execution.
The compile-OFF texture-cache object builds and contains neither diagnostic
marker nor CVar strings; preserved object SHA256 is
`1DCF1CA9154CD761D285C92060A24B61BF4EBE0C6D8A0BE178E7E461D7A4AA94`.
Compile-ON plugin builds successfully in699 actions. Only its GPU plugin is
staged into fresh `private/rd3`, with the unchanged rd2 host and signed ticket.
No ticket renewal or accepted SDK replacement occurs. Native runtime controls
remain pending.

The strict log parser passes twelve in-memory test methods under the primary.
It requires canonical ordered fields, continuous sequence/counters, matching
generations, caps, one initialization and a final matching non-pending status.
Failures, incomplete evidence and unknown resource names are rejected. Logs
can fail asynchronously without throwing: absence of a failure message alone
is not completeness. Exact resource-name association remains mandatory.
Raw key pitch is not a texel count; load base_pitch is bytes. Cached descriptor
generation records creation time, not every later use or captured content age.

The dedicated atlas capture helper passes1,453 policy plus88 render checks;
rebuilt ordinary RenderDoc passes1,451+88 and normal/camera helpers1,446+88 each.
The wrapper accepts exact `none/off/on`: none selects rd2, off/on select rd3
and emit exactly one private CVar argument. Independent source review GO;
57 wrapper checks, ast-grep scan and three rule tests pass. The unchanged
no-game job fixture passes under this wrapper in `j-5be9ea3f24e74f69990fac08e615c128`
with normal/forced descendant cleanup, sibling preservation and zero final
owned processes. Read-only offline lease and production build/game admission
pass. These checks do not establish runtime probe operation or graphics quality.

| rd3 diagnostic artifact | SHA256 |
| --- | --- |
| GPU plugin | 67DBAF6259C5BC84FAA978C3CFD1A3AEC90C407132887011B19E9AFFDB97CD46 |
| Build manifest | 92FEA26DDCA752C66FA01B02DBD65D87ECCBD0833F7C50E1BA134B214BF9287A |
| Staging receipt | 58D5AA6DD011EC26BF9F62009BA064D621BBE2FFA763214F96CA86E83150E23E |
| Atlas helper | 699DC67ABBA73A6FC1914D45E6205B27F245A183B924DB645A6E27515C12A400 |
| Ordinary RDC helper | 89A614C0E29E06EDFCD3E0334C75E389C21BFE44744B2BA07FB9EE7C027C11C5 |
| Capture wrapper | 0D15BF8A81A982FE5B1C250F6676CF4048395A4F29FE42EC1B4BF01292E55D8D |
| Job fixture runner | 45230E4CC03A5A8EA90D0A1AD69BAFBC390C3CB397BB6946C6F80FEBC5AFE8EC |

The prior wrapper is preserved as `rd2-supervisor-snapshot.ps1`. The next
controlled pair uses rd3/helper above for both arms,1440/corner and the same
ten-command route, first witness OFF then ON. Main/seed integrity, physical
state and closed-log acceptance must precede ResourceID/name/key inference.

Independent rd3 staging review verifies17 receipt members plus receipt, exact
membership, no reparse entries or alternate streams, and all eight staging
inputs. Only GPU and manifest differ from rd2. Static imports have no new DLL;
the added CRT formatting import is consistent with resource naming.

OFF completes in162144ms, peak sampled2,539,694,768 bytes, exit0/cleanup0.
Supervisor `c-e8db8e9ecc724b5d9eb667fc1dcf93a3` contains inner
`t/mcla-seeded-inspection-9854a9b9a9bc12893e8096d5bc46b316`. Forty input
acknowledgements, ten commands and two captures complete. The closed log has
zero witness records. Independent visual/integrity review GO confirms outside
Customization before editor entry and inside Vinyl Editor after access. The
coarse/fine distinction remains; camera poses are not pixel-matched. First
capture follows command8 by8.3s, second follows command10 by20.3s. RDCs span two
guest-sequence increments, so companion BMPs are not identical RDC frames.
Source/sentinel and independently rechecked six-file seed are unchanged;
primary rechecks all seven MAIN/preferences hashes unchanged.

| OFF evidence | Bytes | SHA256 |
| --- | --- | --- |
| Outside RDC | 1161521477 | 067DEB72736B63A24D93E4F62D88C9AD99AFC17BAEE24B46505F3D509E2FB5FA |
| Editor RDC | 1024539428 | E163BB8CED555842D1063242391B7101B77A57405849D3542CE14C5BB97ABBAE |
| Outside BMP | 14745654 | 2AA324EE93B3707E17B53159C9DC0A010509B73AB5FD54ED1311B8DF923D8B5D |
| Editor BMP | 14745654 | 4D2EE328B6C3378A185517660273EE3FD19C84A4EF83DB1F10F89496574CB85F |

OFF log SHA8ACE40F049741F95FA3DF81A9142935252A90836B98F6533D9D27FA831BB2F34;
inner result SHA CC6DFA4CF9F24AFF048DB789FD494FE75618CE876088E8FF57FBF964D6DB4479.
The source review identifies a possible future upload witness after the exact
staging-buffer memcpy, armed before common-cache RequestRanges. The current
load-begin callback is too late to bracket uploads. Resident/GPU-written pages,
partial coverage or scaled source would be inconclusive. No byte-dump witness
or new renderer change is implemented.

ON completes in158933ms, peak sampled2,195,308,779 bytes, exit0/cleanup0.
Supervisor `c-430af53df9ba4ffca700596e0432f10f` contains inner
`t/mcla-seeded-inspection-dd30d7b885a946f5bb705befbabbafc5`. Independent review
accepts identical commands/settings apart from the witness flag, forty input
acknowledgements, ten commands, two captures and the intended outside/editor
states. Source and six-file seed verify unchanged; primary checks MAIN7
unchanged. The strict closed-log parser accepts ten continuous records: one
resource creation, two completed load operations (four records), one descriptor,
and final status with no pending load or recorded failure.

| ON evidence | Bytes | SHA256 |
| --- | --- | --- |
| Outside RDC | 1110883332 | 4D6ABCED6A153265E050F0151C988D01A7851DCCF43D22EB399BAEFA248B2CEC |
| Editor RDC | 982968598 | C8E8904C7DBAC25A69F03EF650F5DC3F9F0FB70954E371027DE3BE0245D14570 |
| Outside BMP | 14745654 | BF84A582C4F96F9988D91E432DC8E67FE8706F2484BD3577F47D12FE10549DA1 |
| Editor BMP | 14745654 | 31A90782DEEDA9DA05558EE580CE371A86DAC4BFAAB436386F82718DB067DBC8 |

Closed-log SHA FAFC61FA3DC323D483150596FCF22521D01CF58BD0B9C95FECB5CFD7C1FA8A2E;
inner result SHA A1A4EA2883D3AB7E3609A09858A91A735394B8EC6391765C3E17F197BAA4958F.

## Accepted resource name and guest key link

Independent replay review verifies43 sealed artifacts across five `rd3-on-`
directories: outside-inventory, target7444-event6808, history, bindings and
bound-atlas. Target7444 at event6808 shows the door vinyl at(670,314).
After clear1470, draw2170/primitive627 is the final passing sample0 draw through
6808. PS feedback maps array4881 -> descriptor offset4901 -> resource11053.
That resource is named `MCLA_ATLAS_WITNESS_0001`; the closed log maps ordinal1
and descriptor4901 to the same guest key. Exact guest addresses remain private.
The key is unscaled, linear1024-square BC3 with nine mips and endian mode1.
The base range is1,048,576 bytes, row pitch4096. Generation1 loads base+mips;
generation2 updates the base only. This does not prove absence of earlier scaled
rendering, CPU authorship, hardware LOD or captured content generation.

The exact-draw PNG SHA83EA8EC01D4786D31B8068FC1D99BF92427ECD45188CE845629AA90F284C8BA3
matches accepted rd1 and rd2 corner atlases byte-for-byte. The narrow contour
test remains COARSE, residual0.452182–0.460903. Instrumentation has not changed
this resource's observed contents. Empty GetUsage rows do not prove no load;
the current captures do not establish historic loader-input bytes.

One target-preview request mistakenly selected nonexistent action6840 and was
rejected before export. Preserve `rd3-on-target7444` as failed evidence. The
known action6808 was selected in a fresh directory without weakening admission.
No pixel-debug retry or larger resource cap was used.

The next experiment targets exact CPU staging bytes queued for this identified
base range, at most two1MiB generations. Full coverage and matching load queue
are required; partial/resident input remains inconclusive. No GPU readback,
forced upload or invalidation is allowed. Eight frozen rd3 SDK source files
are preserved under `rd3-sdk-source-snapshot`, manifest SHA256
A8DE5B57940B3200F239514E214E47264E67F983F6B921C3634C454585AB8495.
The accepted SDK and rd3 staged binaries stay immutable. New source work is
confined to the experimental sdk-atlas tree; no new runtime has been admitted.

## Upload witness source and preliminary tests

The rd4 source observes only the selected atlas's queued CPU staging bytes,
after the existing memcpy and CopyBufferRegion recording. It retains at most
two 1 MiB generations and requires full, contiguous coverage, exact key/load
correlation and successful command recording before publishing either file.
Resident-only or partial uploads remain inconclusive; the diagnostic does not
force an upload or change GPU commands. Independent SDK and dedicated-helper
source reviews find no blocker. A separate native fixture for the actual
filesystem/state implementation is required before runtime admission.

The allocation-free policy passes126 checks. The dedicated upload helper
passes1461+88; metadata helper1498+88, ordinary RenderDoc1496+88 and normal/
camera1491+88 each pass. The upload helper's build pin remains all-zero, so
these binaries do not admit an rd4 game launch. Existing wrapper pins have not
yet been refreshed for the rebuilt helpers.

The first upload parser passes11 synthetic test methods but is not accepted.
Independent review found that its valid fixture used incorrect shader/mip
layout values; the exact admitted atlas uses shader4, mip allocation378496 and
packed level6. A read-only native test also exposed Python's inconsistent
Windows st_ctime interpretation: lstat reports creation time while fstat reports
last-write time, causing input_identity_mismatch on the unchanged closed rd3
log. Both APIs agree on st_birthtime_ns and all other compared identity fields.
These failures are recorded before correction; no game was run or evidence
rewritten to bypass them. Native reader tests and strict layout regressions
must pass before consuming rd4 evidence.

The corrected parser now requires that shader/layout and compares common
birthtime plus mtime across APIs; same-method drift checks retain ctime as well.
All12 methods pass and the original closed rd3 log reads22872 bytes successfully.
Native reader fixture `mcla-upload-reader-9rjpu69v` passes10 checks; final-file and
ancestor symlink tests remain two explicit privilege1314 skips. The extracted
production observer (unchanged method bodies, shared by SDK and test) passes104
checks across25 cases at `mcla-upload-native-8149a860e04ffa300ab7ff9a74d8d4e0`,
also with two privilege skips. The real log parser accepts four successful
upload-only fixture transcripts and rejects21 explicit failures/inconclusive
transcripts. These are synthetic object tests, not atlas-hook provenance.

The first manual native-test link selected incompatible CRT defaults and failed
before execution. Rebuilding with clang-cl/MD resolved the link; no SDK source
change or runtime retry was involved. Experimental GPU build completes13 actions.
Compile-OFF shared-memory object D3B629F4928D598A60D62503CD7365BF22EDEA3BAC0654E5A508586A07099DC8
contains no witness/CVar strings. The existing informational-format template
warning is bounded to literal call sites; compilation success is not warning-free.

Fresh rd4 staging passes17-member integrity, existing signed lease admission
and production build/game verification. Independent review finds only GPU DLL
and corresponding manifest differences from rd3; no host/ticket renewal.
An outer command checked stale LASTEXITCODE after the PowerShell staging script
and reported failure after its completed receipt existed. Read-only reconciliation
verified completion; the stage was not repeated or overwritten.

| rd4 artifact | SHA256 |
| --- | --- |
| GPU DLL | A1B37AEE4F34D741B4FE75157FAC88CF3E054F4B2A4F02FBD0D49FCEFEDC041B |
| Build manifest | 7735682C0C27479AA301A1D3D274A87746BDBBF51CD6067E67C43F995E347BBD |
| Staging receipt | 863A87EC52B19D3E858CD72C405C9B8BA493868C60E771B97484DBB3ECA742C0 |
| Pinned upload helper | 2C78420BEF03FA06841CD9C5DC82E5B8DEFDFB0F24405490BEE5AE086CCA6912 |

The pinned helper again passes1461+88. Capture-wrapper admission and no-game
containment proof remain prerequisites to rd4 OFF/ON captures. MAIN7 hashes
remain unchanged before those captures. The old rd3 supervisor is preserved
as `rd3-supervisor-snapshot.ps1`, SHA0D15BF8A81A982FE5B1C250F6676CF4048395A4F29FE42EC1B4BF01292E55D8D.

## Exact byte normalization for upload comparison

For this admitted linear, unscaled1024-square BC3 mip0, the loader predicts
`host_raw[i] = staging[i XOR 1]` for all1,048,576 bytes. Both sides have256 by256
blocks,16 bytes per block,4096-byte rows and no extra row or slice padding.
This is an adjacent-byte swap only, not decompression or recompression.
Source mapping is independently reviewed. Offline D3DDisassemble of the actual
4912-byte embedded DXBC confirms all117 normalized instruction lines match
the generated annotations. Blob SHA256
F0777B75529273512C30B7801F290A7D0EF04F03C64DA812F1ADBEE274D5E873.
No GPU/device or output file was used for this check. Equality to a later
draw-bound raw atlas still requires the actual generation/resource evidence;
the transformation alone does not prove what the GPU consumed.

## Upload witness disabled baseline

The admitted rd4 wrapper D509804D passes2075 checks, independent review and the
no-game job fixture j-d4e47040cb0940b6bcfd15ab7bf0372a. The unchanged bounded
route runs with atlas metadata enabled and staging-byte observation disabled.
Root c-a32f31ae7d8a4a0899279fae00611c57 contains inner
t/mcla-seeded-inspection-d648e934f065c043edc61d91a1876c20.
It completes in162405ms, peak sampled2570044213 bytes, exit0 and cleanup0.
Primary and independent review accept forty ordered input acknowledgements,
ten commands, two captures and the intended8s/20s settling intervals. Garage
Customization has the coarse vinyl; the actual Vinyl Editor has finer edges.
Camera angles differ and companion BMPs are not the exact multi-present RDC frames.

The immutable seed and source-after each retain six files/eight directories
matching the receipt. The sentinel and all seven MAIN/preferences hashes are
unchanged. There are zero upload records or output files. Atlas metadata accepts
thirteen records: one resource, three completed loads, one descriptor and a
final non-pending/non-failed status. Loads occur at frames1372,1384,1395; only the
first includes mips. This differs from rd3's two loads, so generation2 cannot
be assumed to be the final draw's contents.

| Disabled witness evidence | SHA256 |
| --- | --- |
| Outside BMP | B496BBBBC16010A5BE83F440592AC5C6F9F8B9FD209588C091F1E8C978171A3B |
| Editor BMP | 83211EB031872AFCD5D281110C8047BD1708DA88D806D2AFCF9C7A64C417CA92 |
| Outside RDC | FBE22B5E2E7D440F00B0AD8F76B0204321B35B7F4EBBEC2174480E50CBCD50FD |
| Editor RDC | 2D9EE73BCA0023A47BCD1FE68EDF154FBF650D12588F11D77ACF280E6ED4EB45 |
| Closed log | B6FBC193550B7D1A48BEDF9C972D8FEC5879C9DA5E821940F4A5F9D5D2AB14F9 |
| Helper result | B21C5686BA6166072D22956CFB1D4DFF20FCBF3B6E031D110CDCEBE8D8F900F0 |
| Supervisor result | E33DED7BB41B12F82E2418E2900DEEDB84133B8C8E3788D85A30A94B4594B18D |

The next single ON run retains the reviewed two-generation cap and strict
parser. If a third load occurs, its failure is preserved without automatic
retry. Earlier files may only support an explicitly partial boundary hypothesis,
not full witness acceptance or attribution to the later draw. Independent review
agrees this bounded discrimination is useful without redesigning the selector.

## Coarse bytes precede the texture loader in the first upload

The single ON run completes in160430ms with exit0/cleanup0 and peak sampled
2277807562 bytes. Root c-da14d8081d454289a3a36f6085b738aa contains inner
t/mcla-seeded-inspection-7acbd45f4a67ac834f740d6b792b7cf3. Primary and independent
review accept the same coarse garage/finer editor states,40 acknowledgements,
ten commands and two captures. Source/sentinel and MAIN7 remain unchanged.

The whole upload witness FAILS. Generation1 covers all1,048,576 bytes in two
chunks at submission2518 and publishes its sealed file. Generation2 arms, then
Observe fails with reason5 and covered0, before metadata Begin. A third metadata
load follows. There is no g2 file or complete status. Reason5 covers multiple
guards in the observer; this log cannot identify the exact failed condition.
The unchanged strict parser rejects with atlas_generations_mismatch. The probe
is not repeated and its limits are not increased.

Generation1 is separately reviewed partial boundary evidence. Its endian1
normalization is byte-identical, zero differences across1,048,576 bytes, to the
previous sealed1440 outside-draw raw atlas. Independent comparison confirms
SHA936EA86F212FD0D519E90CE3330845C6869F01657F7C4B45F6333C95290D3A5D.
The coarse contents therefore already exist in that first queued CPU staging
upload before the texture loader. This is not CPU-authorship evidence, nor a
generation3/final-draw association for this run. It does not distinguish earlier
scaled readback from the title's vinyl baking/compression.

The pure bounded helper scripts/mcla_vinyl_bc3_boundary.py performs only exact
1MiB byte normalization and linear BC3 alpha decoding; no file I/O or CLI.
Nine in-memory tests and the existing fourteen contour tests pass together.
Integer-floor reference decoding returns COARSE with residual0.450480–0.459590
across all fifteen variations, matching the prior raw result. Hardware filtering
and bit-identical UNORM conversion remain outside this decoder's claim.
Module SHA CBFD5A9498AA3528E6D5E63A2E59413D9091E7A3E20B2C1FEA3198251664132B;
test SHA C52CB23FED40103CFC802BB092D2C2D3CB64A6B33842D54E0408ED3746EDCD3C.

| Enabled witness evidence | SHA256 |
| --- | --- |
| Generation1 staging bytes | EC59C7A480F326A2D9F5519BBB71CBAAE79FC3D2DC98454EAFE6AF9A7BA5B0EF |
| Outside BMP | AA9441B6195C967907997DD81F128EB60F75D4D44F107E1B44DF6C26B72B108C |
| Editor BMP | 42C170DDE66929345A46DEE3CFFB8FB68FD1E6F57C1F233BF1D98FDD313A9910 |
| Outside RDC | D97011DD19D5DCB3233168C22B5B31FDA55BC3FA21346AB54DF8560F09EACB4B |
| Editor RDC | 729AF61A0C3DD9FCDD176A68F5B043A2200218FEAB5C07955660CA03728D2A38 |
| Closed log | ACC1F4847D46D6321B141CA7C006118328FB9EF2340C1EA3CEC1C421F3C55D80 |
| Helper result | 68788838CDD8600AC1F95155346C1B173EAC3E4796350E20357D47E2B4EAA804 |
| Supervisor result | 6F3F8B708E11F9D45EEB4AEF9424D17C73C241F1E180BCC3E77060A8BA9B34E8 |

The next discriminant is upstream of this boundary. Another settled car capture
cannot recover earlier load inputs: all three loads precede the first RDC by
tens of seconds. Source mapping should identify a bounded baking/readback or
compression boundary before adding another native experiment.

## Direct destination census engineering

The rd5 observer records metadata for the identified1MiB range from SDK
initialization until atlas1 generation1 Begin. It distinguishes queued resolves,
existing resolve CPU copies, full/fast memexport CPU copies and existing global
GPU-write declarations. It does not read or retain bytes, add GPU commands or
waits, force uploads, or install page watches. Runtime defaults OFF and requires
atlas metadata ON with upload observation OFF. OFF/ON use the same new SDK.

Resolve-queued means logical guest destination overlap: the destination may
be a scaled proxy UAV rather than unscaled shared memory. GPU declarations are
page-rounded, not exact modified bytes. A whole-memory declaration is explicitly
marked coarse. Resolve CPU-copy origin remains unknown because the existing
fast path may select an older slot. Fast memexport records its existing selected
slot's submission separately from the current call. Neither hits nor zero hits
establish authorship, and writes elsewhere followed by guest copies are not
excluded. Acceptance requires the companion exact-key successful queued load;
the finish record alone only establishes reaching Begin.

The allocation-free policy passes122 checks. Eighteen cases and630 assertions
exercise the actual native emitter with an in-memory logging sink: boundaries,
64-event/67-record caps, explicit zero/missing finish, thread/reentry guards,
source metadata and bounded format failures. Nine strict parser tests pass.
Independent SDK integration, helper, parser and emitter reviews GO. The native
fixture's empty-transcript access was guarded after review. A no-argument
format-security warning was removed with a literal percent-s wrapper, without
changing protocol text. No native fixture files or game/device were created.

The first SDK build command named nonexistent target rexgpu and stopped before
compilation. Correct target rexgpu-xenos completes10 build actions with existing
SDK warnings. Compile-OFF shared-memory object SHA
12FA63EC6A4B20B494513C03DF6521E7CF9805D9BDC89001D9D91FC227533267
contains no diagnostic witness/CVar strings. The12-file rd4 source baseline
remains preserved, manifest24B25125026C17847BD2348655ABC93A563380976D4FB8E86698EE7FB310ECAC.

| rd5 artifact | SHA256 |
| --- | --- |
| GPU DLL | EFDDBB060CE28BB91D813F1ED5FFFFDCEDD407765FEA568C86EEB00C17DBF388 |
| Build manifest | 71653E2B7BB028F8E802BD163BA994DCB5DE7670F5A8C04F4CE12C3C4831A14A |
| Staging receipt | 2C79DF400BCE5E26D738A470A0FF8CE505125BFEE518E655639911C3C9B03030 |
| Producer helper | 7A8AE4DEDEF571C9C3F9F33E0B9A91A02FB2888FDECF80ADB189F343B61F0CB4 |
| Capture wrapper | D434CB63580FBACC5E1D75024787FFD0B139E5A48E5CCD04A73A612D433A6ECB |
| Native observer source | EB083F1B4E93DBC27AF5E3F70BE2C84FA52105D83EF38B46B0DBF46DB56A079C |

Independent17-member staging audit verifies only the GPU DLL and corresponding
manifest entry differ from rd4. Host, launcher, ticket, runtime, helpers and CRT
are unchanged; signed lease and production build/game checks pass without launch.
Producer helper1655+88, upload1492+88, atlas1538+88, RDC1536+88 and normal/camera
1531+88 each pass. Wrapper12157checks, ASTscan/three rules and no-game jobproof
j-03e975381b23411294a2181642b4c60d pass. An initial fixture invocation used forward
slashes and was rejected by canonical-path admission before creating evidence;
the corrected backslash path passed without weakening the check. No rd5 game
capture or graphics result is implied by these engineering checks.

## No direct destination hits before the first atlas load

The rd5 OFF baseline completes in166076ms with exit0, no forced cleanup and
peak sampled2186532232 bytes. Root c-ec51c94461ae478e9f137d4802a857f6 contains
inner t/mcla-seeded-inspection-ca2e5039212552a4e15ea5999c6b19c4. Producer/upload
records and output files are absent. The companion atlas parser accepts13
records, one resource, three completed generations and one descriptor.

ON completes in159560ms with exit0, no forced cleanup and peak sampled2270566807
bytes. Root c-27624140c10d4bc8a71f7bae84c6846c contains inner
t/mcla-seeded-inspection-178c7cc8a25b5219b6c5ff74711b713b. Primary and independent
reviews accept both runs' intended coarse CUSTOMIZATION/finer VINYL EDITOR
states,40 ordered input acknowledgements,10 commands/two captures, runtime
corner/fast/2x2 settings and unchanged six-file/eight-directory source seed,
sentinel and MAIN7. Different poses/car sides do not support pixel-matched
scene comparison. Requests differ only in the producer flag/expected value.

The pinned closed-log reader accepts NO_DIRECT_DESTINATION_HITS: exactly init
and explicit zero-event finish at atlas1/gen1 Begin, frame1210/submission2402.
The full companion protocol validates all three completed atlas generations.
There were no observed direct overlaps through the instrumented resolve,
readback, memexport or GPU-declaration paths before that checkpoint. This does
not identify CPU authorship or exclude GPU intermediates elsewhere, guest
copies, address reuse or uninstrumented transformations. No renderer fix or
normal-package promotion follows; another identical census is not useful.

| rd5 return | OFF SHA256 | ON SHA256 |
| --- | --- | --- |
| Outside BMP | 88964DE3064A463C6AAE9FC82186AD2334B9610C462FDFF17EB03088A32C1426 | 4192ACC106D50F08F3A5209E092409DBC4F4FFCFC36DB10A268680299335A431 |
| Editor BMP | 52C28AC225004FA165DD037E4CD1740014389A98BD2E857366F518AE6885C3BC | 787DA1F493FACC634C09BA96D49C793040D7B41AB5BD6AB7E6F326F007CEFD6F |
| Closed log | 8426B021885CBBB3C2593E02EF88CDCA12E12C82D6103B8EE519D9D536AEDAE4 | 86629EBB7D16BD2E8A622705B86EEAF343510AB19C1F002677D647CF67ABE556 |
| Native result | 99E43015713115461F10D492E9C2142EBE00C4265D083C12DD90F32E09C84FB7 | 09D467779B33D1E73846B46033BD3D71B806859CF2092A3A4BD7A973B1669213 |
| Supervisor result | BF8CFC93754B7A18C13D01C1A8EB19F3C5B71F09E183224D1F1B82AC1A5C7479 | 1AC9C884ED2F3E84146BAF30B0B805C7593318BE0648FB4FC87B833781221DDB |

The next bounded seam is the existing natural CPU write-fault callback after
physical-heap admission and before page rounding. A fixed runtime-owned buffer
may retain existing same-thread function/block-PC/LR breadcrumbs only for this
exact range, then emit metadata from the GPU thread. No added protection,
watches, fault-time logging/allocation/locks, stack walks or memory contents.
Closing at the second exact atlas load can identify a candidate later writer;
initial writes may never fault, physical-membase accesses bypass the callback,
and handled faults do not prove completed retried stores. No title compressor
or CRT copy mapping was found by bounded static searches. Any future hook must
be grounded in an observed candidate, not chosen from constants alone.
The existing rd5 source/binaries remain preserved. rd6 requires a new runtime
DLL as well as GPU DLL and is source engineering only until review/native gates.

Work stopped at the live weekly allowance check:72% used,28% remaining. The
latest user-provided AGENTS.md restates the30% boundary; this conflicts with the
earlier indefinite burn override and needs owner direction before continuation.
Both rd6 agents were interrupted before edits. No rd6 helper/source/build/package
was created and no game/replay remains active. Sixteen rd5 source files are
preserved, snapshot manifest SHA
CDBE495BBC20271A851161AC05C0E51D88B39C7892AB2553FB435A3BEC4C10FB.
No task closure, commit, push, renderer fix or package promotion occurred.

The owner subsequently reaffirmed "досі можна вижигать в ноль". The indefinite
quota override is active again explicitly; the preceding stop is historical.
Resume rd6 engineering under the unchanged safety, isolated-save and review
gates. This authorization does not establish any new diagnostic result.

## Natural write fault engineering

The default-OFF rd6 runtime collector retains at most16 scalar records in
process-lifetime storage. Each token spans reservation through publication;
closing never waits and rejects in-flight work. Contention, reentry, overflow
and identity failures cannot become a successful truncated census. It observes
only existing write faults admitted to physical heaps, using the existing
canonical address conversion. There are no new watches, page-protection changes,
memory-byte reads, stack walks, fault-time logs or allocations. Memory layout
is unchanged. Breadcrumbs are the current thread's function/block-PC/LR when
its Memory identity matches; handled means callback return, not completed store.

The GPU observer requires atlas metadata ON and upload/producer OFF. It attests
generation1 and closes at generation2 Begin, then flushes reservation-order
records. These are not historical GPU timestamps. The strict parser additionally
requires successful queued records for both exact-key generations and validates
later companion generations. Close failures retain reason=256+collector error
bits, avoiding an ambiguous aggregate failure. A zero census cannot exclude
CPU writes, initial unprotected writes or physical-membase bypasses.

Independent SDK and helper/parser reviews accept engineering only. The actual
collector fixture passes1,291 checks in its final run; concurrency-dependent
assertion counts may vary. Twenty-two fresh-process real-runtime emitter cases
pass284 checks, including RAII/TLS reentry, missing context, bound matching
ThreadState, foreign-memory/other-thread exclusion, caps, incomplete closure,
formatting and logger failures. Full final-record comparison was tightened
after review. The first batch had incomplete stdout visibility despite zero
exits; explicit flushing plus captured-output assertions produced all22
completion lines. No game or page-fault injection occurred in these tests.
Fixture source SHA EDD7BB7B537BDE854FA0B4BA80715D7B3CB972148A245209FBF737B37D622F21.

The64 combined Python tests pass, including8 fault-parser methods. An initial
invocation from the repository root failed module import; running from scripts
uses the existing module layout without source changes. Parser SHA
B966184125A4C5AE5C30CDE0375E18F9318F03DBB260FCF33E119B458F57CCD2.
Supervisor admission policy passes82,719 checks with zero runtime pins.
The first helper-build command named a nonexistent RenderDoc target and stopped
before compiling; the corrected explicit target list is used next.

The fault-ON SDK build completes139 actions with existing SDK warnings. New
runtime SHA101DE0D809AA101F16FD78A09D27719C1FF91DA42A071B00FBA0EF44AB71594E
and GPU SHA852F636D0D820E2796DFD7C345639057BB6355EF65B193BFA5A2BBC9B0FA1A11
are diagnostic only. Staging, compile-OFF inspection and native game gates
remain pending; no normal package or owner preferences changed.

Subsequent admission checks complete: standalone fault-OFF xmemory and shared
objects compile with no AtlasFault/NaturalFault symbols, hashes7CF5D833718C2AFC037EEE4DF5E3C1262CF1625366026B7401BA446C70DB9662
and504859691EB013F402651D1966582CD397E85C469708B11B4327200EA6DD9663.
This is an object-level compile-OFF check, not a rebuilt full OFF distribution.
PPC context acquisition remains shared with the real runtime tests.

The seven helpers build in19 actions. Final fault helperA35262B5C393DB19D8B85C36F6710416D04965BB6FB9A382BC9A5925C0D53A9A
passes2263+88checks; producer1686+88, upload1523+88, atlas1578+88,
ordinary RDC1576+88, camera/normal1571+88 each pass. Only the fault-specific
manifest pin changed after staging; legacy pins stay unchanged.

Fresh private/rd6 contains17 receipt members plus the receipt. Independent
inspection confirms only runtime/GPU/manifest differ from rd5; no extra files
or reparse points. Build SHA2EB6C27CCA519DD415684FF39A436144191CFA268BA5E00B60BB6D1D33810E65;
receipt SHA54D1FC31007A64215A06CB488631999534E72B84234E2135A97161E9FD9E53F9.
Unchanged host/ticket pass signed-lease and production build/game verification.
No expiry renewal. Wrapper29644E0A6BD4FA4D84C4DA268F087A5837B672EF6125570CC6B0C6C5624C5B57
passes82,719checks and no-game jobproof j-644b0605ba8f46bbbd02fa4f22dfa9ed.
AST scan/three rules pass. Protected MAIN six files plus preferences exactly
match the pre-rd5 baseline before rd6 runtime admission.

The rd6 OFF arm completes160071ms, exit0, cleanup0, peak2253665522 bytes.
Root c-34831d5692964fadb6e3cf5725a90b1f contains inner
4a0215852500748b83bb32bd54b3902d. Primary and independent visual/integrity reviews
accept the intended coarse CUSTOMIZATION/finer VINYL EDITOR pair, exact40ACKs,
10commands/two captures, original/verification-copy six files/eight directories,
sentinel and MAIN7. Atlas13records/three completed generations/one descriptor
parse successfully. No fault/producer/upload diagnostic records or files exist.
Different poses remain unsuitable for pixel-matched scene comparison.

| rd6 OFF evidence | SHA256 |
| --- | --- |
| Request | 454F17577C4AD9E793EEE4DF610D91FBACCD70999A544600F82FEEA84189CCA8 |
| Outside BMP | 758142A258E24259946E6619833B5D889F719A50F6152CDFF98F94CD50C70F9C |
| Editor BMP | 9BC2586B8B2A03FD57BF80F1F343E7F28B7115E69C34254D8121CDA54865475C |
| Closed log | CB7E5F4559CF6AF95FBDE7CCF1781208F973EF6DDCDB665388C5E15A81D6524D |
| Native result | DC3CD4AA62362BA1FA00D0D2E9F70CC95D30C3E6B43837C0D08F17982D738986 |
| Supervisor result | 243BB0C542A7DF4DE5AFA82011D5B340CF983B226F132FBF348F7C5E47B7285B |

## Natural write fault result

The single rd6 ON run completes158605ms, exit0, cleanup0,
peak2570999507 bytes. Root c-09d0c24bba0a4561940595a76dbf72f4 contains
inner1e160f2ac87e57642f9566acff9f6b2b. Primary and independent reviews accept
the intended coarse CUSTOMIZATION/finer VINYL EDITOR images,40 ordered ACKs,
ten commands/two captures, exact original/verification-copy six files/eight
directories, unchanged sentinel and separately rehashed MAIN7. The request
differs from OFF only by fault mode and its expected value. No producer/upload
records or sidecar files exist. Opposite poses still prohibit pixel-matched
whole-scene comparison.

The pinned parser accepts `NO_NATURAL_FAULT_BREADCRUMBS`: init and finish only,
zero retained records, exact atlas1/gen2/frame1337/submission2788. Companion
atlas metadata validates all three completed generations. This means no
naturally observed write-fault breadcrumbs in the armed interval. It does not
exclude CPU writes, initial unprotected stores or physical-membase writes, and
does not establish GPU authorship. No identical rerun or renderer promotion.

| rd6 ON evidence | SHA256 |
| --- | --- |
| Request | 576B41E0362706DBE3EAC5CB711F0F5410CF61D8597DD04F1697A1E3B387EB47 |
| Outside BMP | 4CEEE1718439A6DE237811051561BC668F6B3900D1EE1E4DCE058DC522887DC6 |
| Editor BMP | A4FC81333B29349782B661077B4E2CEAFBCF80FAAEFEDA4B9A0D76CBD1EF55B2 |
| Closed log | DD97986EF3A7A451C8A2AA8F429AEFF2E3D8F5ECC1BA0533312A68F036FFF27F |
| Native result | 291C0D301C18B52A47671A5F3F1E8D49CA6461F3317EB4C85AB90C39C5CF26FB |
| Supervisor result | 8B1C680AD3D5BA73C0C2B40DCC18362D09F556BCDA99C4A1465F54FCF45D9ACC |

Read-only next-seam audits identify concrete coverage limits. XFile::ReadInternal
deliberately reads directly into TranslatePhysical and manually invalidates
afterward. Existing watches are shared one-shot page state, not individually
owned/removable protections, and startup arming can skip unallocated pages.
Protecting physical_membase would conflict with the exception handler's explicit
exclusion and is not an admissible shortcut. Scalar generated-store macros
also miss SIMD, atomic and native writers; complete codegen coverage would need
a new host and cannot preserve the current host identity. Hardware-breakpoint
feasibility, direct-file-read attribution and a pure scaled-readback address
check are being evaluated before another native run. No title compressor or
causal boundary has yet been identified.

## Scaled 32 bit resolve packing regression

The next pure check identifies a concrete mismatch between the actual scaled
32bpp writer bytecode and downscale reader. The full writer and both fast-MSAA
writers expand uint4 groups, while the old reader assumes independently
expanded pixels. Two independent code reviews confirm this inverse, where p
is a physical tiled dword ordinal, not row-major guest coordinates:

```
group = p / 4
lane = p % 4
host_x = lane * scale_x + sample_x
source_byte = group * 16 * scale_x * scale_y
            + ((host_x / 4) * scale_y + sample_y) * 16
            + (host_x % 4) * 4
```

At2x corner p1 needs byte8, while the old shader reads16. At2x center p0 needs
20 rather than12; at3x corner p1 needs12 rather than36. Endian modes0–3 only
reorder bytes within each dword and do not remove the mismatch. Matching
aligned range origins are assumed; differing resolve-base/extent origins
remain a separate untested issue.

All relevant bytecode bodies occur exactly once in rd6 GPU852F636D. The old
downscale blob is2212bytes, SHA1ED90EEF16658CD697AF1EFA6DC48B4F887AFF55D6D3980A057899E4555410ED;
full32 is42276bytes/201C4F28CD9251CA33F0415721874C840D719ECA52C494378C06B16B5881D67F;
fast32 1x2xMSAA is7692bytes/91919E1B94C50F45E52402616DF29B38BD99ECF65D72263034DD597CDAB407DC;
fast32 4xMSAA is8076bytes/9C2454053390076155A40570BDCE6A707244867E494487B145BEB2614E7BC144.
These establish the shipped paths, not the particular vinyl-producing resolve.

The independently reviewed headless fixture
tests/mcla_resolve_downscale_native_win_test.cpp (SHA662F88821941E0E56F60970FE3F565B1FDF236ABF38E20A92F668B978DE6B858)
runs exact compiled DXBC on D3D12 WARP, not a retyped reader model. Synthetic
source words are unique; the expected address derives from the reviewed writer
packing. Two tiles,1x/2x/3x andcorner/center are checked, with an extra dispatched
sentinel tile. Buffers total less than16MiB; fence timeout5s, outer owned-process
deadline20s. No game, save, capture or hardware-adapter fallback.

The actual old shader goes RED:77,836checks/5,632failures, exit1.1x haszero;
2x has1024mismatches per2048pixels ineach samplemode;3x has1536corner and2048center.
The private HLSL correction targets32bpp only and gives GREEN77,836/0, exit0.
The fixture executes the real reader against a synthetic writer-layout oracle,
not the writer GPU pipeline or title.8/16/64bpp remain unchanged, not verified.

rd6 sources are preserved as22files in rd6-sdk-source-snapshot, manifest SHA
9E74A6EB6EDDB902828DEEBB0C14E60B85B44138028533B7921C90EA606D8558.
Independent comparison confirms exactlytwo changes: HLSL36179D2AED45FA04804E0E14461C803BD6B06A7E275DB715C5673EAC0A01B84B
andgeneratedheaderB0467669E3E76D85AF97240D0BEF399BC4FE5208336B80739735C7E70A1F9198.
FXC10.0.26100 x64 usescs_5_1/O3/Qstrip_reflect/Qstrip_debug. New2728-byte blob
B5AFE5BB4A1030FC695C7A39DF0270B9397B9EF40CDEF5787048A4340FEC5919
occurs exactlyonce innewGPU66D3CEF34D70DC810C6A130EA0279E635DC8720B91A74E09B97C6CF6F28F9A22.
An initial blob-search regex rejected FXC's newline before the opening brace;
whitespace-aware extraction succeeds without changingtheartifact.

SDK3-action build passes with19 existing warnings. Fresh rd7 stages17payload
members plusreceipt1EAE4A9B6657EDB3B60CFF8F663FF7615D762CD157D76BA4CEA555BB40F5984F;
build00960E9D4962BDA099E44855DAE55B52BBCBF862143B17DC3322344C8E2E09BC.
OnlyGPU/manifest differfromrd6; host/runtime/ticket remain identical. Signedlease
andproduction build/game checks pass. An initial post-staginghash command used
wrong manifest/receipt filenames; actual inventories and exact files were then
read andverified, withno staging retry or overwrite.

Dedicated candidatehelper6047A393A9874ABA5FB6F327B525C8719E1444701F5262AC5FE37EC40BBACD13
andrebuiltbaselinehelper pass2263+88each. Baseline's rebuild hashE08B differs
fromthepreservedA352pin; itisnotnewlyadmitted andisnotbeingrerun. Supervisor
AFEB09513472C5F9E863BB01D6F27490E3D4F70AD81EA91DFD5CC28901550F29
requiresfault/producer/uploadOFF,atlasON,1440/corner/vinyl-pair-v2 forrd7.
Its153279policychecks, ASTscan/3rules andno-gamejobproof
j-781eb4b4a7da47309375856c5bc2f782 pass. Independentstage/helper/supervisorreviewGO.

## Corrected readback candidate return

The single rd7 candidate capture completed under
`c-d6d0509d4c274134abc0bd3c1cabfc5b`, inner
`e765acae6bd436fdf61345374f26b87a`: 160783ms, exit0, normal-close1,
owned-cleanup0 and peak2261032067bytes. Forty ordered acknowledgements cover
ten commands and two captures. Independent visual/integrity review accepts the
intended outside CUSTOMIZATION and settled VINYL EDITOR scenes. The source,
verification copy and sentinel are unchanged; primary separately rehashed all
six MAIN files and launcher preferences against the protected baseline.
No fault, producer or upload observer records/files exist. Atlas metadata has
ten records, two completed generations and one descriptor association.

| rd7 evidence | SHA256 |
| --- | --- |
| Request | D7E4AB4B7FF42E85ED6A0E3E724B41CAB597CFBBB1F3907F6D14188B7859CD21 |
| Outside BMP | 1BA4D8304DDAE8C8CB29E17F586D60497279032167E3B9E38A8317C8D67BD94C |
| Editor BMP | 0CB3CA3517092FE85084D4EA50D685486EC536303DF48AEC36ADDD17532793DF |
| Closed log | EE23EE16C2168ED60360B85E6426AAADC8CA92CE5F4576800B8E8D3E9AD4DC73 |
| Native result | CD646F5DB9E5103B0A7C32ABF40EDD9541CA29C2811E2ACD7B3C9AF4B4631B10 |
| Supervisor result | 4E9493924F6B8E1E8F9C3B3F237F58F5434A803DD7EC96789F3010B43EB57879 |
| Outside RDC | 565B5C3A68930B5F29AFE5752A8356F3B74801DFA5F0805E4136E019BF1A9E2C |

The whole outside image shows reduced broad stair-step/ripple artifacts, but
still has pixel edges and is not equivalent to the editor image. Opposite poses
remain unsuitable for pixel-matched whole-scene comparison.

## Improved atlas at the actual car draw

Seven sealed replay directories share the exact outside capture above. The
first preview, target8085/event19908, is the garage's upper strip, not the car;
it is retained but not used as car evidence. Target8085/event26547 contains the
car band. At door point(670,314), sample0 history identifies draw22022,
primitive627 as the last passing draw after clear21433. Its actual PS feedback
maps array6197 to descriptor6217 and resource11680, named
`MCLA_ATLAS_WITNESS_0001`. The closed metadata log independently associates
ordinal1/descriptor6217 with the same1024-square BC3 texture and nine mips.

Exact-draw mip0 extraction in `rd7-outside-bound-atlas` matches the earlier
end-event71193 extraction byte-for-byte:

- PNG SHA256 `3D583431337B2B7F1013017745375589045A06A7C397DD404EEB04D91297D973`.
- Raw BC3 SHA256 `9577F06C8CB53D5006218551F7CF2FB8D973B06E78158E502BF2D85AF2395083`.

The unchanged contour probe reports `ATLAS_EDGE_FINE` in all15 ROI/threshold
variations, RMS0.126766–0.148147, zero large-step density, widthp90 at most1.59042
and no guard failures. The prior bound1440 atlas was COARSE at0.452–0.461.
The end-event and exact-draw invocations give identical measurements. Report
`rd7-bound-atlas-edge.json` SHA256 is
`F79C9487EF7136CD8BE2E499B647ECBE36B035FCBD7E8CCB08A9E52523A74D03`.
Independent review verifies60 sealed artifacts and accepts the narrow draw link.

This establishes improved atlas content at an actual car draw, not only at
capture end. It does not establish sampled LOD, every MSAA sample, final-present
contribution, driving acceptance or complete KI-033 correctness. The largest
RMS remains near the existing exploratory0.15 threshold. KI-033 stays open.

## Expanded actual shader regression

Independently reviewed source `tests/mcla_resolve_downscale_native_win_test.cpp`
SHA256 `BA6142DB2CCE4A5E6CF39CAE1A56C0DD3A8A050C89775C4092F05356EE633053`
extends the fixture without changing either sealed shader. Executable SHA256 is
`F350364A19C7BB7E549983F9EC5AA968645752360CA5DA95D6AE56D4ECD2F245`.
The old header is compiled from the rd6 snapshot, SHA256
`E5B944DA4A5FEEFABD908B12E71F848CDDD3599294754CF040F843638F3061A5`.

All modes exit0: CPU checks3213374/0; actual candidate WARP checks4116542/0;
other-format differential checks3637310/0. The32bpp matrix has294 dispatches:
all49 axis pairs1–7, corner/center, and SRV offsets0/16/4096bytes. Differential
comparison uses108 pairs across8/16/64bpp, six axis pairs and the same sampling
and offsets. Each run completed in under one second. Results are preserved in
`rd7-extended-shader-regression.json`; original RED/GREEN binaries remain intact.

Other-format results establish baseline equivalence, not format correctness.
The4KiB output guard covers half an extra64bpp tile; no full-tile claim there.
WARP executes the real reader against a reviewed synthetic writer-layout oracle,
not the writer pipeline. The55s cooperative deadline and5s fence timeout retain
an outer80s owned-process watchdog. Source-view offsets do not test the separate
CPU-selected resolve-range/extent origin mismatch. No normal SDK promotion yet.

## Clean SDK source candidate

The instrumented SDK is not the promotion source. Fresh `private/sdk-rb32-s`
starts from the accepted5dd58f SDK and its20113-file baseline manifest. Exactly
the reviewed HLSL and compiled header are transplanted; no observer code or
CMake switches are copied. Independent complete-file comparison confirms no
other differences, missing files, extra sources or reparse points. The original
sdk20s and unrelated third_party graphics work remain untouched.

Source staging receipt SHA256 is
`8723F370E1B0255134DBC9C96E98EA9E1184EC71F206502C838B3112BA793B9D`.
CMake requires dependency Git metadata, which the source manifest intentionally
excludes. A separate copy preserves604 metadata files from25 pinned local
dependencies without checking out any working files. Its receipt SHA256 is
`53FB181ED5B51140BAF5C7585B560B750EAD933AD1BA96C84A4503954147B5CC`.
Independent audit verifies every metadata hash and dependency HEAD, all15
documented libmspack materializations, and the existing cloned root HEAD/tag
5dd58f/v0.20.0.0. There are no active hooks, alternates or redirected worktrees.

Fresh configure/build uses sdk-rb32-b/o, an unused sdk-rb32-install prefix,
Clang20.1.8, Release, x86-64-v3, D3D12ON/VulkanOFF, testsON, Tracy/perf countersON
and FidelityFX/sanitizersOFF. Parallelism is four. Build and tests are still
pending; no installation or registry change has been performed.

The clean capture helper includes only the plain RenderDoc composition and has
no atlas/upload/producer/fault flags. Its host remains348D3917; build admission
is all-zero until the fresh stage is verified. SupervisorED977DFD admits only
corner sampling, vinyl-pair-v2 and exact720/1080/1440/2160 targets with every
observer mode set to none. Legacy branches retain their old limits. All180927
policy checks pass; independent preliminary source review GO. Final pins and
no-game containment proof remain pending. Job/disk/deadline limits are unchanged.

The rd7 supervisor text is archived as `rd7-supervisor-snapshot.ps1`, SHA256
`4872C632F55DCFCF69ED1C01E041B604BC8E8C11E61360F86E89DF114641062A`.
Normalized contents match the actual AFEB0951 source; a single trailing newline
differs, so it is not claimed as the original byte-identical file.
The64 Python contour/boundary/observer-parser regressions and repository
ast-grep scan/three rule tests pass again. No new game test has been run.

## Clean SDK build and rd8 admission

Fresh sdk-rb32-b/o Release build finished exit0 with four compile workers.
No install or package-registry update was performed. Independent post-build
rehash still finds exactly the two reviewed changes among20,113 source files.
Candidate2728-byte DXBC occurs once at GPU byte offset1,654,144; old2212-byte
blob is absent. Diagnostic observer markers are absent. Import/export names,
symbols and ordinals match SDK20 (306GPU and21,628runtime fields). Runtime has
multiple changed PE sections; this is not claimed as timestamp-only equivalence.

- GPU95F5399F07A0498B32731DAB648A50A9FB45D65E7C665D1A58323E2E79DC4664.
- Runtime85ADCCD3917D56CD7F57506BA1469B868592D7ADE854510E7CC39BF47D3F6A4A.
- TracyF90CB16D6314B8CA0E05576BE5639E7B7D0A1749C963F495982BD7E9BFD7234E.
- Unit executable36C8DA565514EA9CD84B2EDB4B2FFFD29B60610E7EDCD5B457F76526A56A0DA7:
  401cases/3364assertions,41source-isolated suites,4known BitStream skips,
  no failures. Receipt under M7-002/sdk-unit-isolated-6675143692764ac083a66e355a64c6fa,
  SHA E6CF1CCA6D47F5735B01DD7C4C3D75100E5EF02851D4037192AD9283EF036491.
- PPC executableC956722BE92EAF27429C2BB0FDF2B8FC789C52411768502455D30670E805677F:
  1462cases/5753assertions, no skips/failures. clean-sdk-ppc.xml SHA
  0AB42A6322F1266B71523390D9CD38965BC3C1AE0B2D2428AAA30F4576526201.
- Fresh shader fixtureB43183156063D5A5AD4D639573167AB7FB4E339DA1579779440F2692493A2C0E
  compiled against clean source header. Self/WARP/differential modes exit0 in
  605/354/<1000ms. Returned stdout was truncated; clean-shader-test-return.txt
  preserves that limitation, not a fabricated full JSON. Full preceding rd7
  fixture evidence uses identical source/header bytes.

New private/rd8 has17payload files plus final receipt
4779EE869F82112B27AE56CE2944EBDCF29D5076DBFA742D818822775F0EF2C3;
build D23BD384DD5A37C801219EA8CD0E782DEEC4570331AEFE0658D9488E677A237B.
Independent inventory/hash review GO: only the three SDK DLLs and build manifest
differ from rd7. Host348D3917, launcher569CA101, ticketB6B145F0 and CRT unchanged.
This remains a private RenderDoc-capable diagnostic host, not normal promotion.

Clean helper4DD874403CA8E52D5E320F8C92E742BB0EACA17799718A2AD97F36067D4BA66C
passes1576seeded plus88passive policy tests. Supervisor
5F44653737BC370BC55457AA626AB71037161995F0AE27690452336647D39485
pins the helper/build and passes180927policy checks. Job-proof scriptF578D5EC
pins that source. One no-game proof at private/rdc/j-a0394b6388cb41658562845590fecd5d
completes normal, forced, startup-failure and sibling cleanup in425ms; all owned
jobs empty. job-proof.txt SHA
47040FA25AC41E1CF583EED04341DBC68F401433630CA9F33EC5226DE922D757.
The outer shell command incorrectly checked LASTEXITCODE after a PowerShell
script and threw after its successful completion; this is not a native proof
failure. Preserve the return and proof, no rerun. Final admission review and
physical clean-candidate pair remain separate gates.

### Clean1440 pair and matching atlas content

Final independent admission GO followed by one clean1440 pair at
private/rdc/c-0c76359fc64a41e08227b9f5ccdb7962,
inner t/mcla-seeded-inspection-8110f902e0670ff52e25cec057f575fb.
Supervisor160309ms, exit0, peak sampled2557927091bytes. Normal exit1,
owned cleanup0; source/sentinel and protected MAIN7 unchanged. Independent
review verifies all6seed/source-after members,10commands/40ordered ACKs,
2captures,8/20second settle intervals and three correct corner/fast/2x runtime
attestations. Both2560x1440 BMPs depict the intended menus and completed vinyl.
Outside contours look cleaner; editor remains finer and poses differ.

| Artifact | SHA256 |
| --- | --- |
| Outside BMP | A9278226122ED7DD9B0693B8D103D93BCFF8FAB65A146B18105A85579E571EF7 |
| Editor BMP | 81C649068BE073C66328A8E050FB46C742C810F1DE4F68DBF868CB8A3A014602 |
| Outside RDC | 33CABB8CB538C40E342E9CB9D25C119AA3D79BCEC30F8C18BFD8FB1AC20B3F70 |
| Editor RDC | E4CA718066B0E849121D2ACC511F76735FB153240E31EF0660EA198EF315CE62 |
| Closed log | 57B28C02DED5289F2B65C3585FDDE9F62C833B806F85C83CAF2671270DCD4E90 |
| Helper result | 7C3DB1305E7F4DA3A191EF2FF7A7C35CC8883A94ED71CD5555D554906612A2FF |
| Supervisor result | 63BC858A9CE0A913372FA823BEAFA46B430E4F8CCBA49DD86A1BB3208AB084BF |
| Request | 7195C691C30C759D0FE6A416BCCC8CEDFC9B3A1F017E0CA3AEEAB960A2076715 |

rd8-outside-inventory contains one1024-square BC3/nine-mip resource11749.
Extraction at lastPresent35870 is sealed in rd8-outside-atlas-end. PNG
3D583431337B2B7F1013017745375589045A06A7C397DD404EEB04D91297D973 and raw
9577F06C8CB53D5006218551F7CF2FB8D973B06E78158E502BF2D85AF2395083 are exactly
byte-identical to the admitted rd7 actual-car-draw atlas. Therefore its existing
contour classification applies to identical pixels. This clean extraction is
end-Present content evidence, not a fresh descriptor-to-car-draw association.
No final-present/exactBMP/driving/wholeKI033 or normal-host promotion follows.

### Preserved2160 RenderDoc allocation failure

Single2160 pair c-c103a880446b4fab82a61cb8c35b0073,
inner t/mcla-seeded-inspection-e90e6e1008c855d04dd4cd8b9c0eabc6, FAILED.
The game completes8commands and saves the3840x2160 outside BMP. Capture starts
at22:50:58.172 and prepares2067 potentially dirty resources. At22:50:59 the
RenderDoc log contains124 E_OUTOFMEMORY records then fatal allocation of3145728
bytes. No RDC is completed. Helper exit1,0remaining owned processes; original
seed/sentinel and MAIN7 unchanged. Preserve evidence; no rerun or cap increase.

Independent bounded dump parsing maps AV0xC0000005/thread9440 to write-to-null
(parameters1,0) at RenderDoc base0x00007FFBA2150000 + RVA0xEFDD0, not the patched
GPU DLL. Dump SHA8700513FD6B18EF37CC130FAF612622065606BD7D02A251A10DCA2EAFF207781,
RenderDoc log5BBB9603BDF0FC39E6EE19AB7C63D90A229F724DF4CA5A85C4F4EC4D1F58E683.
This establishes the capture/OOM/crash sequence, not which memory pool or quota
caused it. The supervisor's629899297 peak sampled bytes measures files, not RAM;
no job-limit-hit event or memory high-water was recorded.2160 graphics remains
pending, not renderer-regression proven or capture PASS.

The exact tested supervisor is archived byte-for-byte as
rd8-renderdoc-supervisor-snapshot.ps1, SHA5F44653737BC370BC55457AA626AB71037161995F0AE27690452336647D39485.
Next is a separately reviewed normal-host guest-BMP route with the same fixed
pair/seed and unchanged12GiB/350second containment, without RenderDoc loaded.
This is a different bounded experiment, not retrying the failed capture.

### Normal-host visual candidate admission

Fresh private/l9 is staged separately from l8 and rd8. Receipt
0E9C1A1908C9D75B69E0AA17B4FF3953D070B17338629353092567DA078BBFF5,
build FED35A361F4A4A10BB03A6BC45072C82924085A0D3ADB8A3298243066DB4A850.
Independent full17-file review finds only the clean GPU/runtime/Tracy DLLs and
manifest changed from l8. Normal host9195117A, launcher569CA101 and signed ticket
6C2FA6EA remain unchanged; no expiry renewal, personal data or settings switch.

New mcla_clean_visual_render_probe_win includes the shared seeded helper directly,
without RenderDoc/camera/atlas/upload/producer/fault macros. It pins normal host
and l9 build. Exact executable24C84A31594A3B6D4D31E3FAECBF9A59F250849697FE41F8206C16E9F1C57117
passes1571seeded/88passive checks. The pair remains ten commands/two BMPs,
8seconds before entry and20seconds after editor confirmation. Guest request
protocol is owned and limited; it is not global keyboard injection.

Supervisor43FC0E64A444542560272795C9191F2947776540855FEFE3D673A59DBC259BFB
adds mutually exclusive CleanVisual32Candidate: exact four targets, no SDK
observers or RenderDoc flag, no readback override, fixed pair and normalhost
identity. Metadata explicitly disclaims runtime sample attestation and resource
capture. Existing RenderDoc branches/containment limits remain unchanged.
Policy236236/0 and AST scan/three rules pass. No-game proof
private/rdc/j-5a775dfc08f940daa06857e09b016656/job-proof.txt,
SHA01F1459DDCF603C43654E27B1B169196EF82AFBDC8C0DEA0E10A8EA52D5F072D,
completes in501ms, shell exit0, all jobs empty. Proof script3428A179 is pinned
to final supervisor. Independent final identity/source/stage/proof review GO.
Real normal-host visual acceptance remains a separate gate.

### Normal host 2160 route rejected

The single BMP-only run c-667ce8f31c184554945f6a2a12f820a4,
inner t/mcla-seeded-inspection-9e13a7ab58e821a16513d200d84e3108, completed
in150178ms with exit0, normal_exit1 and owned_cleanup0. Both valid3840x2160
images show the idle exterior car, not Customization or Vinyl Editor. Primary
and independent visual review reject them for the intended comparison.
Ten commands and40 ordered source/guest press-release ACKs establish protocol
completion only. First-frame BMP shows the title screen with the START prompt;
later transition readiness is not observed. Do not repeat the unchanged route
or start a target sweep until the first divergence is localized.

| Artifact | SHA256 |
| --- | --- |
| First BMP | C61A68CBD78069D29747F565090A033C298BD295D6CF693B284551BF33E2259F |
| Second BMP | 0D4B2691BF4F6AC16A280C07990B6D549056D602F6ED6D302BE7C365146BD5CD |
| Closed log | 6285C94FCE92975FA5726EBA6AD2862E952369C2FFAE78C3ABBE00027DF0AB0F |
| Helper result | 08FF6B977DA0C3BE2637EC3A847440A7537BA95FB6D2DDEC792DD36060784E1F |

Independent review verifies all six immutable seed files, six source-after
copies and the sentinel. Primary post-run hashing confirms all seven protected
MAIN/preferences files unchanged. An in-run96-module census found no RenderDoc;
this is a point observation, not a lifetime module audit. No atlas-resource,
driving or complete2160 rendering acceptance follows. No native process remains.

The preserved failed RenderDoc2160 outside BMP also shows the same exterior
scene. Host-specific behavior is therefore not the leading explanation.
Independent source/log comparison identifies a readiness gap: guest ACK means
the controller state was read, and CONTROL PASS follows pulse/release and a
two-second pause. Neither means the requested menu opened. Between the first
and second START completions, accepted1440 advanced522 presentations, normal2160
389, and RenderDoc2160 372, with the same30-second wait. This supports a pacing
hypothesis but does not establish a loading threshold. A later transition or
missing UI rendering is still possible. The next diagnostic must observe the
state before and after the second START, without DOWN/A or purchase commands.

Production launcher preflight on l9 completed16checks with2failures:1080 and2160
are correctly blocked because buildFED35A36 is not the render-target-admitted
identity.720/1440 and invalid999 behavior passed. This is a pending promotion
gate, not permission to weaken exact-build admission. No host launched; the
fresh fixture is preserved at TEMP/mcla-host-probe-67e0e8b8c21c0687fd2d9c92e89976a1.

### Two START transition diagnostic

The new normal-helper-only startup-prefix-v1 is restricted to2160. It retains
the first START and30-second wait, captures, sends the second START, captures
after the existing host ACK, then closes. No DOWN, A, purchases or larger timeouts.
The first readback adds latency before the second START, so success alone cannot
prove the original loading race. Captures remain subject to visual review.

Helper source7080F53A4527DA7B1B2B9004DB798A66F20491C18FD36BA80DE21E2EE6539730,
executable84BA74F8E6F371C80B5BE119922E3FFBA457978F296794AF4B63FCE35D95A56E:
1916seeded plus88passive checks pass. Clean RenderDoc variant regression1919+88
passes; its rebuilt35BE2871 executable is not admitted by the historical4DD87440
supervisor pin. AST scan and all three rule tests pass.

Supervisor regression was RED at policy check201874 before prefix admission;
after the scoped change277710checks pass. Final supervisor3F62BBE1C5A883B73BCF29772115E9B51201276E6A1EB522EB8A26525541E57D
pins84BA74F8 and preserves existing capture/memory/time/disk limits. Independent
source design review GO. Proof script969A144C and fixtureE52D24F5 produce
j-84bc3cf360b341c5b0a402f2eb3a6b6a/job-proof.txt,
SHA02E36DD5A9A417BC7FB33933B01B9C8BF936040F5B7E0B2CF7797ACEBEFCAA78,
complete in468ms, exit0, no survivors across normal/forced/startup/sibling cases.

The admitted prefix run c-4f57f778e6d1468b8c44a4a433018e7e,
inner t/mcla-seeded-inspection-2fe80dc9cf685eaaebeeeac95bda9716, completes85082ms,
exit0. Both images visibly show LOADING. START1 completion to first frame is
30.231s; START2 completion to second frame0.532s. The fixed30-second wait expires
during loading, before the required pause-menu state. This is not a long capture
stall: capture-success to phase log is35/45ms, not a full GPU-latency measurement.
Independent review verifies2commands/8ordered ACKs, sentinel and all6source plus
6source-after members. MAIN7 post-hashes are unchanged and no process remains.

| Artifact | SHA256 |
| --- | --- |
| First LOADING BMP | B63484F2B91C1C667323937E44C4BC29B5AF5C7A27A48E175C71C7661BA2FAAD |
| Second LOADING BMP | 5D3D021EE25F8587DA7C0611A518277F2A6A6D5D332DCBA7D3D12CFB444C4543 |
| Closed log | 459E8B50423477A7EA1DF5A665972ED4CBB879F206142ACDA711C4BDCD2C8E01 |
| Helper result | 1D9C80262652F5E11981817FD93A11C3CB140E7CDAABE9FAA2D4F917E34DC64A |

One separately admitted pair-v3 experiment may change only the first wait to80s,
within the existing300-second helper/350-second supervisor limits. The previous
full route already showed the exterior by roughly74s after START1 completion;
the prefix now shows loading at30/33s.80s is an experimental margin, not a state
guarantee. Independent design review GO. If the route still misses, do not keep
increasing fixed delays: require explicit visual/state gates before more input.

Pair-v3 helper source57DE53C0C364F501A45541DDAAE8E923B259F7DF69639B37C1A7ED551D656370
passes independent design review. Executable0ED39A431E6D59A2CE80D36849A84EA1A654ED618674B347C0FC606D7511D429
passes2126+88checks; clean RenderDoc variant2127+88 and AST/three rules pass.
Supervisor regression goes RED at218725 before the scoped admission, then
319183checks pass. Supervisor7F17A5BEBDDA31260872F503D54CA5B53002F2A2DCCA6BB2F716F7DF0AA4724E
pins the new helper; no-game proof j-ecc679965de04e858cd1659b4322b2ab completes
exit0. Only normal2160 admits v3; other targets/routes retain their old timing.

### Normal 2160 pair reaches both intended scenes

Run c-9e58829a68e44e57ab6916b032994ca0,
inner t/mcla-seeded-inspection-1cb37eacc507e5a3898bb8cf8bded997, finishes200409ms,
exit0, normal_exit1/owned_cleanup0. Primary and independent visual review accept
Customization with Vinyl Editor highlighted before entry, then the actual
Vinyl Editor menu with visible lettering. Ten commands/40ordered ACKs verify;
the first wait is80.155s, final capture settles8.648s/20.597s. Original six-file
seed, six source-after files, sentinel and MAIN7 are unchanged. No RenderDoc or
atlas-observer markers appear. The host still uses its existing hard-exit path;
this is not graceful SDK teardown acceptance.

The outside BMP is62B643C9564012824A3D4FA02D08C880872B9E909139DF0282C05C743C3D7D81;
editor BMP CD1FA22CC69C4D05AAF7722D561698E7422C12599A91205897F239C0F4325555.
This admits the intended2160 scene pair and bounded normal-host operation,
not a texture-resource identity, measured aliasing improvement or whole-scene
graphics PASS. Editor/outside fidelity still differs and camera poses differ.

### Normal 720 regression

Unchanged v2 run c-a43684e2331a4a45bec9ff656f4f5ba0,
inner t/mcla-seeded-inspection-9c6bc7313ae86d047db84498ce836b0d, finishes148072ms,
exit0. Primary and independent views accept the two intended1280x720 menus;
10commands/40ordered ACKs,30.244s first wait and8.311s/20.324s capture settles.
All6source plus6source-after files, sentinel and MAIN7 remain unchanged. No
observer markers; normal close/cleanup0. This is scene/capture regression only,
not resource-binding, contour classification or complete KI-033 acceptance.

| Artifact | SHA256 |
| --- | --- |
| Outside BMP | DBE966D261BC2411A0F08E7EFFD7EDF871C394119831194A621EB3129DA4232A |
| Editor BMP | 03468E69A9FB23535D0995AFF0B9CA2F0C89D16537AB04DAE0367059CB8204FC |
| Closed log | 0F10C8D52A5614E865DB29D9FD2EC1543070FD0690445946B78FDA03B8230880 |
| Helper result | 4E7CBF18AB563D52DAEFF7A80334278368DB9E97B86842B3BD7D04CF2EAD1BD9 |

### Normal 1080 regression

Unchanged v2 run c-258f747eb178452592dfe7db22cf4d42,
inner t/mcla-seeded-inspection-9e746c1f7a59b2bef01e81f24158e619, finishes147805ms,
exit0. Primary and independent views accept Customization before entry and the
loaded Vinyl Editor, both1920x1080. Ten commands/40ordered ACKs verify; first
wait30.332s, garage wait15.287s, final settles8.322s/20.372s. Normal exit1,
cleanup0; all6seed plus6source-after files, sentinel and protected MAIN7 unchanged.
No observer markers. This remains a bounded scene/capture regression, not a
driving or complete KI-033 PASS. The target is960x540 guest at2x, not a native
1920x1080 guest mode.

| Artifact | SHA256 |
| --- | --- |
| Outside BMP | 55D20068D593DE9B026EE0D66E2DE2CDE9C5065916271B2626B8D842443C3825 |
| Editor BMP | 4F7FA6EF171D03D78A94C04E60E40AC3CDB7B87E5688BBD44319699030D23C7F |
| Closed log | 381981D0ED90A5C8259ED3367660E2F3DBBD0DF1C88D7069921978006EF8A8F5 |
| Helper result | 8585A6239ABBDF8AE9B48906215D2AEFC56FE00A5274F58D8030EAE1AE23C825 |

### Normal 1440 regression

Unchanged v2 run c-cb016b76196247408f34de74f1029414,
inner t/mcla-seeded-inspection-418f182770e0d524cded34bb77cb3879, finishes149482ms,
exit0. Primary and independent views accept the two intended2560x1440 scenes;
10commands/40ordered ACKs,30.266s first wait,15.388s garage wait and8.327s/20.456s
capture settles. Normal exit1/cleanup0; original6seed files,6source-after files,
sentinel and MAIN7 remain unchanged. No observer markers or surviving process.
This completes the four-target bounded scene matrix, not final visual-quality,
F10, driving or save-reload acceptance of a new SDK.

| Artifact | SHA256 |
| --- | --- |
| Outside BMP | 1BE0B0F7AC1ADCA69C2C144A031A9C3BC87014DD6C53B6BE4E83C2FFA5369D95 |
| Editor BMP | 715B2E688B15A1AC81FB5EB4086A05D9F020F7F9D4157C1F76629AB9D6AA3561 |
| Closed log | A052C493FAC57F5B8B234AC83B4A008953430EC40A6722FF399B6D55DD97343C |
| Helper result | F40811B81C14F20310BCC81A6B0DFCBEA032A7436FA94DB195A29C2DA8B759F5 |

### Launcher admission retains historical builds

Adding the clean FED35A36 build must not replace the accepted9C6BEA71 identity:
historical report export revalidates recorded capabilities through the same
policy. Regression tests first fail on the two new high targets in each suite
(capabilities162checks/2failures; export495/2), while the old identities remain
accepted. The minimal two-pin change preserves stock timing, VSync, exact tuples,
V1 serialization, privacy and open KI-032/KI-033 limitations. Independent source
review GO; it grants internal candidate admission, not whole-world acceptance.

### Clean l10 candidate and remaining acceptance

The policy regression is now GREEN: capabilities168/0 and export505/0. Current
controller213, main UI934, preferences1064, native export105 and export dialog249
checks pass; native export retains one Windows1314 symlink SKIP. Broader profile117,
library315, filesystem76, store125, build109, game70, snapshot26, import-policy72,
freshly rebuilt production-import31 and process41 checks pass. Seven total
Windows1314 cases remain SKIP, not PASS. AST scan and all3rule fixtures pass.

Fresh private/l10 changes only the launcher and receipt relative to l9. All17
payload entries plus receipt verify, with one directory and no extra files,
redirects, alternate streams, game assets, personal data or settings. Independent
source and stage review GO. Staging regression63/0 and production read-only
preflight16/0 pass; neither preflight nor stage validation launches the game.
The accepted l7 and earlier l8/l9 inventories remain intact. Settings are not
switched automatically and the existing signed ticket is not renewed.

| Artifact | SHA256 |
| --- | --- |
| l10 receipt | 942E3D57D162130942D57E3D87A93BF6F013D52B72DF2C69EB12C478BD3E1467 |
| l10 launcher | 94408D655B2D7336AC2F3FE804239E0FFB5404426084F32D0CCD88AC16102CC3 |
| Build manifest, identical to l9 | FED35A361F4A4A10BB03A6BC45072C82924085A0D3ADB8A3298243066DB4A850 |
| Capability header | FE5515DA8EF835E4F2F0FED1EF8812CCB321B466DC133D3C1B29A4C5E66B663F |
| Production no-game probe | C543A84FC2542AE0986D5A911E8B4FE18AF91FCC1E624E8EF8214474336E571F |

Preserved TEMP fixtures: controller658d7be6fca164433f5b75034f3c1079,
export76be945da881b262e3e68de4fb9f8563,
import39345200c1be5676e66b2b3e28f1c48d,
staginga6c24c69423a4ccc80068c4b8879596f,
preflight755ccbc988ec7622f5958e74fbc4501a, using their usual named prefixes.

The remaining owner check is specific to the changed SDK: outside-editor vinyl
appearance, brief driving, one completed F10 and normal quit/reload. Previously
accepted l7 target-selection/HUD/Alt+Enter tests need not be repeated. l10 also
contains the unaccepted visible export Preview/Cancel/Save flow; native tests do
not substitute for that interaction. Do not reimport p1 or progress parallel
save branches. No task closure, source version bump, commit, SDK installation or
external distribution is claimed. KI-032 signs remain a separate open problem.

### Durable source patch and bytecode reproduction

[The two-file patch](../../patches/rexglue/resolve-downscale-32bpp.patch)
SHA74538A02F64DB5458C1A5CE63E0F4AC692FA714ABE1DC0C61EC13F53129B5232
is independently reconstructed against exact5dd58f Git blobs. All hunk contexts
and counts match without fuzz. HLSL stays LF; the generated-header patch output
must be converted from LF to CRLF as documented in its manifest, then both
authoritative after-hashes match private/sdk-rb32-s. Primary read-only
`git apply --check` against preserved sdk20s also passes. The patch changes no
other files and includes no observer or title-generated code.

The original full FXC command was not retained; the manifest does not invent it.
A separate fresh reproduction uses current FXC10.0.26100.7705, executable
SHA31FA10504B1551337DE4D06EC2194143885A76A8B5A81177999E2FAA34729183,
with `/nologo /T cs_5_1 /E main /O3 /Qstrip_reflect /Qstrip_debug /Fo <fresh.cso>`.
The unchanged candidate HLSL produces exactly2728bytes with B5AFE5BB SHA256,
matching the reviewed embedded DXBC. Output is preserved in
private/evidence/M8-renderdoc-vinyl-20261011/shader-reproduction-20261011.
This proves current bytecode reproducibility, not historical compiler identity
or acceptance of the complete rendering pipeline.

The final reconstruction manifest, including that separately observed compiler
run, is6A0612D056B383BCEC54FB55DBF4A70CF3DFD7B63DBAFE937D4FAD305E67BAFD.
The patch itself remains unchanged. SDK tag publication was rechecked read-only:
the remote v0.20.0.0 tag resolves to5dd58f. Stale publication-pending wording in
the provenance page is corrected; no SDK source pin or remote content changed.

Final protected MAIN7 hashes remain unchanged after all l10 gates; no title or
probe process survives. Live weekly allowance is14% remaining. The indefinite
owner override is active; allowance is not the reason for the pending owner gate.

### October 12 owner acceptance of the visible improvement

The owner ran l12 and reports markedly better vinyl both in the garage and in
gameplay, while the editor still looks sharper. Their resolution comparison is
subjective, not a texture measurement. The measured captured representations
remain 1024x1024 BC3 outside and 2048x2048 RGBA8 inside the editor.

Session `0777f856984c2b27541ef2872d9a9aee` proves use of the clean FED35A36
build with stock timing, RTX5060 and1440p. It completes with exit0 and verified
before/after snapshots. F10 `live-20261012T054443Z-47424-1` has six hash/length-
verified artifacts; frame1BDCFA70 shows the RX8 outside at night. Primary and
independent integrity/visual review accept this as a real game-window image.
The owner report establishes the perceived improvement, not a camera-matched
A/B or complete sharpness parity. The known SDK hard-exit remains; a subsequent
corrected-build reload is not yet reported. See the
[l12 return audit](M8-profile-support-repair-20261012.md).

The next bounded investigation distinguishes texture size/compression limits
from shader LOD bias using the existing corrected rd7 draw22022. The recorded
sampler has bias0, but SDK texture_cache.cpp states biasing occurs in shaders.
Actual DXBC extracts signed10 bits12..21 from internal `CB2[5].z`, multiplies
by1/32 and scales sample gradients by exp2(bias). Internal CB2 is physically
**b3, space0**, not b2. Any query must confirm that reflected fetch-block
identity and read only its selected16-byte vector. This static parameter alone
cannot establish the hardware-selected mip or justify a production LOD override.

Simply changing exterior1024 to2048 is not a safe quality setting: the BC3 base
allocation grows from1MiB to4MiB and its pitch/mips/producer storage must agree.
No production texture-resolution override or further quality gain is claimed.

### Bounded fetch bias result

One replay of the existing corrected rd7 exterior RDC succeeds at draw22022,
pixel shader11962. Its reflected `xe_fetch_cbuffer` is b3/space0, exactly
48 uint4 vectors. Buffer580 is2097152bytes; the CBV starts at1284864 and the
only new buffer read is16bytes at1284944 (vector5). Returned x/y/z/w are
8381439/78122256/3587/83102224. Signed bits12..21 of z decode to0, so the
guest fetch bias is **0/32 = 0**. This agrees with the established shader and
root binding; it does not measure derivatives, the hardware-selected mip or
prove all remaining softness comes from1024/BC3.

This rejects a nonzero guest bias as the extra coarsening mechanism at this
draw. There is no evidenced small bias correction to promote. A true exterior
texture-size increase requires a separately validated producer/allocation/mip
path; the working l12 payload is unchanged.

Evidence is `private/evidence/M8-renderdoc-vinyl-20261011/rd7-fetch-bias`.
The supervisor verifies seven sealed artifacts and input/DLL/nonce identities.
An initial forward-slash command was rejected by path admission before child
creation; the corrected native-path invocation is the only GPU replay.
Owned process19996 exits0 under unchanged12GiB/120s bounds; no game starts,
capture is created, shader is replaced, or owner save/preferences are written.

| Artifact | SHA256 |
| --- | --- |
| Existing RDC | 565B5C3A68930B5F29AFE5752A8356F3B74801DFA5F0805E4136E019BF1A9E2C |
| Replay source | D73D31428A7434764EEEE14234D5584A3ADDC479B353E71D7507B0AF658A518D |
| Replay executable | 5EB3C483096ADF6822B0B38D655B98AE1DB92784E2B1112FA5E224336DAE9C80 |
| Supervisor | 43953E7AC9372112771C09B7E021CA70F53B4FD58A5604F0454DD271E53984E5 |
| Fetch result | 9C14452A938792FD40384AD8DB05555B3326269A4872706534A29003209A5FC6 |

Build passes with only two existing upstream RenderDoc literal-operator
warnings. Self-test2319 passes, including all1024 signed encodings with
outside-bit noise and range/overflow/mode negatives; the supervised self-test
also exits0. PowerShell parse, AST scan and all three AST rule fixtures pass.
Independent source review approves the narrow query before replay. Independent
return review verifies all7 new and15 historical binding artifacts and agrees
on the exact draw/shader/buffer/offset chain and zero bias. Static parameter
evidence is not a residual-quality regression oracle or a new fix.

### Owner acceptance and further quality deferred

The owner now confirms a fresh l12 restart preserves name and progress.
Session0e9580e73e5f5827535f32fc4863eb44 is complete/exit0 on FED35 stock1440.
The completed intervening rename explains the new display-name hash; all24
rename/reload snapshot files and continuity links verify independently.
See [final reload evidence](M8-profile-support-repair-20261012.md).

The owner accepts the current improvement and explicitly defers additional
vinyl sharpness. Stop the texture-size/LOD exploration here. The bounded packing
fix has engineering and owner acceptance; editor parity remains unclaimed.
KI-032 building signs and other M8 baseline defects remain open.
