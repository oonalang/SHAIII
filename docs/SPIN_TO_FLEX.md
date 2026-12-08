# Spin To Flex

`SHAIII/OPTIMIZED` adds **Memory → Lucky Draw → Spin To Flex** for local Lucky Draw reward previews. It uses the amount entered under **Memory → Cod Points**. Crates are outside this feature's scope.

The implementation supplies locally constructed reward objects to the native Lucky Draw reveal handler. With Spin To Flex selected, the intercepted Lucky Draw payment paths never call their original purchase functions, including when validation fails or the local balance is too low. It does not send a shop purchase or box-open request, update the numeric account wallet, grant real inventory items or save simulated rewards to disk.

## Use

1. Enter an amount under Memory → Cod Points and apply it.
2. Enable Memory → Lucky Draw → Spin To Flex. The switch becomes available after the supported native profile and required helpers are ready.
3. Open a standard Lucky Draw and use its spin control.
4. The local balance is charged the current price from that screen. The native reward popup displays the selected result. Supported base animation code is used when it is decoded and available; otherwise the result is presented immediately.
5. Received slots are excluded from later local spins for that draw. Its reward grid receives owned visual clones when the native grid refreshes.
6. Fully close and restart the game process to discard the local balance setting and simulated results. Resuming an app that Android kept running continues the same session.

Applying a new amount explicitly tops up or replaces the remaining local balance. Repeated normal runtime updates preserve deductions. Turning off Spin To Flex restores normal native purchase handling for future taps. Clear the Cod Points field to restore native CP text, then refresh the currency screen if needed.

## What the previews include

The native reveal popup receives the reward ID, type, quantity and duration from the active Lucky Draw catalog. The grid can show those slots as received during the current process. Original catalog objects and account inventory entries remain untouched.

The simulated result is not an equippable inventory grant. This change does not add an inventory item, synchronise ownership to other devices or automatically apply a skin through SkinHax. Local result selection uses the catalog's available probability fields, with uniform selection when no positive weights are available. It does not reproduce server-side pity rules, guarantees, escalating prices or account-specific odds. The price comes from the current native screen; the simulation does not invent a separate price progression.

Unsupported contexts, closed/stale views, insufficient local CP, in-progress native animations, pending native results, malformed catalogs and unavailable allocation helpers produce no local reward or debit. They also do not enter the intercepted native purchase paths while the switch remains selected. Other shop flows are not redirected into simulated draws; a flow sharing the Lucky Draw payment entry point is blocked if it cannot be matched to the active supported Lucky Draw view.

## Source layout

| File | Responsibility |
| --- | --- |
| `src/main/jni/System/Hooks/SpinToFlex.h` | Published toggle/readiness and native helper signatures |
| `src/main/jni/System/Hooks/SpinToFlex.cpp` | Profile checks, payment interception, session results, managed model construction and native presentation |
| `src/main/jni/System/Hooks/CurrencyDisplay.h` | Exact integer parsing, configured/current balance, explicit top-up and atomic local spending |
| `src/main/jni/UI/CurrencyDisplayControls.h` | Single amount field and touch keypad |
| `src/main/jni/UI/ApplicationUI.h` | Cod Points card and separate Spin To Flex toggle |
| `src/main/jni/Migration/FeatureRuntime.h` | Runtime publication and installation retries |
| `src/main/jni/Trigger/NativeProfile.cpp` | Wait for known encoded helper bodies to be decoded |
| `tests/spin_flex_test.cpp` | Managed-object fixtures and purchase/reveal boundary checks |

## Supported native profile

The profile is tied to the supplied ARM64 game dump, not to function names alone:

- Dataset: `https://huggingface.co/datasets/jeudhehs/dump`
- Pinned revision: `60f0056cd45d4efdf161f11e40fe03ad6ab943d0`
- Dump: `Dump 1.6.59.cs`
- Dump SHA-256: `f370b52ac099770074b888a745e0d255407c6ea6d5314f10561a10e2927954b6`
- Native GNU build ID: `056d6390cc712865`

| Entry point | RVA | Use |
| --- | --- | --- |
| `LuckyDrawController.RegisterDelegates()` | `0x8F7AE8C` | Capture the active draw controller on its UI lifecycle |
| `LuckyDrawController.OnClose()` | `0x8F94B64` | Clear the weak controller reference |
| `LuckyDrawPaymentProcess.StartPaymentProcess(context)` | `0x57F3C98` | Intercept the current payment path before its purchase processing |
| `LuckyDrawController.GoToDraw(index)` | `0x8F88A6C` | Intercept the legacy draw path |
| `LuckyDrawRewardsMgr.SetRewards(prop,item,index,style)` | `0x77FA1C8` | Pass a received-state clone to the native reward view |
| `LuckyDrawController.get_LuckyBoxInfo()` | `0x8F7AC6C` | Confirm the active catalog |
| `LuckyDrawController.OnNotifyLuckDrawRewardOpen(event)` | `0x8F8A92C` | Present a locally prepared result |
| `LuckyDrawController.ShowGetRewardPop()` | `0x8F8AFC8` | Validate the reveal handler's native popup target |
| `LuckyDrawController.BeginAnimation(index)` | `0x8F8EF68` | Optional verified base animation, virtual slot 55 |
| `LuckyDrawController.RefreshRewards()` | `0x8F8EB70` | Optional verified base grid refresh, virtual slot 53 |
| Native managed object allocator | `0x33FE4B0` → `0x33FE73C` | Allocate GC-managed objects |
| Native specific-array allocator wrapper | `0xC330C90` | Allocate a managed array with an existing array class |
| Native GC write barrier | `0x33F0164` | Publish managed reference-field writes |
| `Prop..ctor()` | `0x467530C` | Initialise a fresh reward's reference fields |
| Protobuf `R(Prop,ProtoReader)` | `0x4591720` | Validate the metadata/type reference used to resolve `msg.Prop` |
| Native metadata initializer | `0x337C0F0` | Initialise that method's metadata references |
| `EventMsgPool.Alloc()` / `Recycle(event)` | `0x7749584` / `0x77496B8` | Allocate and recycle the local message |
| `BaseEventMsg.CreateEventMsg(...,object)` | `0x8A4E5CC` | Create a one-payload local message |

Before installing hooks, the code verifies the module build ID, executable segment bounds and all five entry-point prefixes. It then validates the thirteen helper prefixes. Known encoded bodies remain unavailable while their recorded disk prefixes are still present. Partial installation retries do not re-hook successful entries. Optional animation and refresh calls require the exact expected base vtable pointer, method metadata, executable segment membership and a decoded body. Unknown overrides use the immediate reveal path instead of being called through an unverified pointer.

`RegisterDelegates` captures an active UI controller without retaining a managed object as a permanent native root. On close, the reference is cleared. A current payment context can also identify its controller through the `CouldDraw` delegate's target; the code then confirms that the controller's active V2 button still holds that exact context. This covers cached/reopened controllers without accepting a context from another shop screen.

## Local transaction

A transaction runs on the calling game/UI thread:

1. Check feature access, an enabled local CP balance, active controller, idle animator and absence of a pending result. Native CP-label hook readiness is independent of local spending.
2. Read the native quote, payment index and buy count. Resolve the selected `ShopPaymentInfo` from `CodmShopItem.m_ShopConfig` → `ShopConfig.PaymentList`, using the native one-based payment index. Require its `PaymentType` to be CP/diamond type 2, a nonnegative final price, and 1–10 results.
3. Match the quote's box object to the active native catalog. Read a stable snapshot containing at most 64 reward entries.
4. Exclude server-received slots and slots already received locally for that box. Select without replacement for this spin, and choose quantities within the catalog's bounds.
5. Construct a real GC-managed `List<Prop>`, its `Prop[]`, and each `Prop` using verified native allocators. Reuse type identities from the existing initialised deposit list and resolve the Prop class through the checked serializer metadata reference. Initialise each Prop with its native constructor.
6. Allocate a pooled event and initialise it with one payload: the new `List<Prop>`. Validate that the resulting Params array contains exactly that one object.
7. Recheck access and selection state, prepare the controller's transient result fields, and atomically deduct the local price. An unsuccessful deduction restores those transient fields.
8. Record primitive reward keys in the session ledger, present the native reveal, restore the user's skip-animation preference and recycle the event.

A transaction guard prevents nested or concurrent local draws. Native animator status prevents another local draw during the reveal animation. The session ledger holds up to 2,048 primitive reward keys; it has no managed pointers, file path or save callback. A full ledger blocks further local awards rather than growing without a bound.

## Why the result message has one parameter

The supplied native reward handler reads Params[0] as `List<msg.Prop>`, stores it as its current reveal list and finds the corresponding grid indices. If Params contains a second element, it treats that as `CSLuckyBoxOpenRes` and calls the native reset/update path.

The local event deliberately contains only the reward list. It is passed directly to the reveal handler, not broadcast through the global shop/event bus. No fabricated `CSShopBuyRes` or `CSLuckyBoxOpenRes` is dispatched, and no native account/inventory response handler is called by this feature.

Received grid states use a separate GC-managed `BoxShowPropInfo` clone. The clone copies the original model's fields, sets `show_got`, and publishes copied managed references through the write barrier. The source catalog object stays byte-for-byte unchanged. The clone can be retained normally by the native UI while the session ledger stores only IDs.

## ABI and memory handling

Instance callbacks preserve their native instance and method-metadata arguments. Generated static helpers use the placeholder argument where required. `BaseEventMsg.CreateEventMsg` is an instance method and is called on the event returned by the pool. The object/array allocation helpers use their native helper signatures.

Managed objects use the native GC heap. There are no static C++ buffers pretending to be managed objects. Array capacity, list class, allocated class and event payload shape are checked before presentation. Managed field reads and copies use `managed_read`; invalid or read-only memory causes an unsuccessful local transaction. Reference writes receive a GC write barrier. New reward models stay on the calling thread's stack or in managed references during construction and are retained by the native controller after reveal.

## Paid-draw currency fix

The initial implementation incorrectly read `LuckyDrawPaymentContext.CurrentPriceType` at `0x34`, or the legacy button's `m_currentPriceType` at `0x184`, as a currency enum. Those fields contain `LuckyDrawPriceType` discount flags: OriginPrice = 0, CommonDiscount = 1, Free = 2, LimitDiscount = 32, DrawLimitDiscount = 64 and ActivityCoupon = 128. Requiring that field to equal 2 rejected ordinary paid draws. The original fixture also used 2 in that field and failed to expose the mistake.

The fixed reader uses `CodmShopItem.m_ShopConfig` at `0x18`, `ShopConfig.PaymentList` at `0x208`, the selected one-based payment index, and `ShopPaymentInfo.PaymentType` at `0x24`. The dump's native static `CodmShopItem.GetShopPaymentInfo(ShopConfig,int)` at `0xBC53998` also selects `PaymentList[paymentIndex - 1]`. Reads are bounded to 32 payment options and validate the model types. Neither the context nor legacy discount flags decide the currency.

The regression fixture uses actual CP payment models with price flags 0, 1, 32, 64, 128 and 161. The normal-price fixture fails at the first reveal assertion on the original code and passes after the reader is corrected. It also checks selection of non-first payment options, refuses coins/items/coupons even when price flags equal 2, and rejects missing or malformed payment models. Local spending remains available while the separate CP-label formatter hooks initialise; an enabled configured local balance is still required.

## Reproducing validation

```sh
tests/run-currency-display-tests.sh
tests/run-spin-flex-tests.sh
tests/run-migrated-feature-tests.sh
tests/run-trigger-tests.sh
JNI_INCLUDE_DIR=/path/to/jni/includes EGL_INCLUDE_DIR=/path/to/egl/includes \
  tools/capture-ui.sh /path/to/captures
```

The Spin To Flex AddressSanitizer/UndefinedBehaviorSanitizer fixture checks profile refusal, helper readiness, partial hook retry, metadata forwarding, native passthrough when disabled, single and multiple local rewards, nonrepeating slots, local balance deductions, failed allocation/capacity/event construction, unsupported currencies, malformed contexts, insufficient CP, access loss, pending results, busy animation, readonly storage, closed/reopened controllers, the legacy entry point and unchanged source catalog bytes. The currency/runtime fixtures check that a normal publication tick does not refill spent CP. Native-profile tests cover waiting for encoded spin helpers.

The real ImGui/EGL fixture checks the simplified field and toggle at four viewport sizes. Production and preview ARM64 libraries build, and both pass Android API 28 dynamic-import audits without missing strong imports or text relocations.

These checks use native helper fixtures and the supplied dump/library bytes. No physical Android device or live game account was attached. They do not establish that every live Lucky Draw variant animates correctly. Device validation should cover a single spin, a multi-spin where offered, insufficient local CP, reopening the draw, turning the switch off, and a full process restart. Check the actual CP balance before/after a local spin to confirm it remains unchanged. A game update requires rechecking both layouts and native code profiles before changing the supported build ID.

No code comments were added.
