// =============================================================================
// VanGUI 2.0 — macOS (Cocoa) Platform Backend — implementation (Objective-C++, ARC)
// Copyright (c) 2026 TeamVanilla. All rights reserved.
// =============================================================================

#include "vg_platform_osx.h"

#if !__has_feature(objc_arc)
#error "vg_platform_osx.mm must be compiled with -fobjc-arc"
#endif

#import <Cocoa/Cocoa.h>
#import <Carbon/Carbon.h>
#import <GameController/GameController.h>
#include <time.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace vg { struct VgPlatformOSX::Impl; }

// Private, but long-standing, resize cursors (fall back to public ones).
@interface NSCursor ()
+ (id)_windowResizeNorthWestSouthEastCursor;
+ (id)_windowResizeNorthEastSouthWestCursor;
+ (id)_windowResizeNorthSouthCursor;
+ (id)_windowResizeEastWestCursor;
@end

// Receives text through the macOS text input system (dead keys, IME, emoji picker).
@interface VgKeyEventResponder : NSView <NSTextInputClient>
@property (nonatomic, assign) vg::VgPlatformOSX::Impl* owner;
@property (nonatomic, assign) NSRect imeRect;
@end

@interface VgAppObserver : NSObject
@property (nonatomic, assign) vg::VgPlatformOSX::Impl* owner;
- (void)onBecomeActive:(NSNotification*)n;
- (void)onResignActive:(NSNotification*)n;
@end

namespace vg {

struct VgPlatformOSX::Impl {
    NSView* __weak       view = nil;
    VgKeyEventResponder* responder = nil;
    VgAppObserver*       observer = nil;
    id                   monitor = nil;
    std::vector<VgEvent> events;
    std::string          clipboard;
    VgMouseCursor        cursor = VgMouseCursor::Arrow;
    bool                 cursor_hidden = false;
    std::array<NSCursor*, static_cast<usize>(VgMouseCursor::Count)> cursors{};
    double               time_base = 0.0;
    // Gamepad state for change detection
    std::array<bool, k_gamepad_button_count> pad_buttons{};
    std::array<f32, k_gamepad_axis_count> pad_axes{};
    bool                 pad_connected = false;

    void push(const VgEvent& e) { if (events.size() < 8192) events.push_back(e); }

    static double now() { return static_cast<double>(clock_gettime_nsec_np(CLOCK_UPTIME_RAW)) / 1e9; }

    static VgKey map_key(int kc) {
        switch (kc) {
            case kVK_ANSI_A: return VgKey::A; case kVK_ANSI_B: return VgKey::B; case kVK_ANSI_C: return VgKey::C;
            case kVK_ANSI_D: return VgKey::D; case kVK_ANSI_E: return VgKey::E; case kVK_ANSI_F: return VgKey::F;
            case kVK_ANSI_G: return VgKey::G; case kVK_ANSI_H: return VgKey::H; case kVK_ANSI_I: return VgKey::I;
            case kVK_ANSI_J: return VgKey::J; case kVK_ANSI_K: return VgKey::K; case kVK_ANSI_L: return VgKey::L;
            case kVK_ANSI_M: return VgKey::M; case kVK_ANSI_N: return VgKey::N; case kVK_ANSI_O: return VgKey::O;
            case kVK_ANSI_P: return VgKey::P; case kVK_ANSI_Q: return VgKey::Q; case kVK_ANSI_R: return VgKey::R;
            case kVK_ANSI_S: return VgKey::S; case kVK_ANSI_T: return VgKey::T; case kVK_ANSI_U: return VgKey::U;
            case kVK_ANSI_V: return VgKey::V; case kVK_ANSI_W: return VgKey::W; case kVK_ANSI_X: return VgKey::X;
            case kVK_ANSI_Y: return VgKey::Y; case kVK_ANSI_Z: return VgKey::Z;
            case kVK_ANSI_0: return VgKey::Num0; case kVK_ANSI_1: return VgKey::Num1; case kVK_ANSI_2: return VgKey::Num2;
            case kVK_ANSI_3: return VgKey::Num3; case kVK_ANSI_4: return VgKey::Num4; case kVK_ANSI_5: return VgKey::Num5;
            case kVK_ANSI_6: return VgKey::Num6; case kVK_ANSI_7: return VgKey::Num7; case kVK_ANSI_8: return VgKey::Num8;
            case kVK_ANSI_9: return VgKey::Num9;
            case kVK_ANSI_Equal: return VgKey::Equal; case kVK_ANSI_Minus: return VgKey::Minus;
            case kVK_ANSI_RightBracket: return VgKey::RightBracket; case kVK_ANSI_LeftBracket: return VgKey::LeftBracket;
            case kVK_ANSI_Quote: return VgKey::Apostrophe; case kVK_ANSI_Semicolon: return VgKey::Semicolon;
            case kVK_ANSI_Backslash: return VgKey::Backslash; case kVK_ANSI_Comma: return VgKey::Comma;
            case kVK_ANSI_Slash: return VgKey::Slash; case kVK_ANSI_Period: return VgKey::Period;
            case kVK_ANSI_Grave: return VgKey::GraveAccent;
            case kVK_ANSI_KeypadDecimal: return VgKey::KpDecimal; case kVK_ANSI_KeypadMultiply: return VgKey::KpMultiply;
            case kVK_ANSI_KeypadPlus: return VgKey::KpAdd; case kVK_ANSI_KeypadClear: return VgKey::NumLock;
            case kVK_ANSI_KeypadDivide: return VgKey::KpDivide; case kVK_ANSI_KeypadEnter: return VgKey::KpEnter;
            case kVK_ANSI_KeypadMinus: return VgKey::KpSubtract; case kVK_ANSI_KeypadEquals: return VgKey::KpEqual;
            case kVK_ANSI_Keypad0: return VgKey::Kp0; case kVK_ANSI_Keypad1: return VgKey::Kp1; case kVK_ANSI_Keypad2: return VgKey::Kp2;
            case kVK_ANSI_Keypad3: return VgKey::Kp3; case kVK_ANSI_Keypad4: return VgKey::Kp4; case kVK_ANSI_Keypad5: return VgKey::Kp5;
            case kVK_ANSI_Keypad6: return VgKey::Kp6; case kVK_ANSI_Keypad7: return VgKey::Kp7; case kVK_ANSI_Keypad8: return VgKey::Kp8;
            case kVK_ANSI_Keypad9: return VgKey::Kp9;
            case kVK_Return: return VgKey::Enter; case kVK_Tab: return VgKey::Tab; case kVK_Space: return VgKey::Space;
            case kVK_Delete: return VgKey::Backspace; case kVK_Escape: return VgKey::Escape; case kVK_CapsLock: return VgKey::CapsLock;
            case kVK_Control: return VgKey::LeftControl; case kVK_Shift: return VgKey::LeftShift;
            case kVK_Option: return VgKey::LeftAlt; case kVK_Command: return VgKey::LeftSuper;
            case kVK_RightControl: return VgKey::RightControl; case kVK_RightShift: return VgKey::RightShift;
            case kVK_RightOption: return VgKey::RightAlt; case kVK_RightCommand: return VgKey::RightSuper;
            case kVK_F1: return VgKey::F1; case kVK_F2: return VgKey::F2; case kVK_F3: return VgKey::F3; case kVK_F4: return VgKey::F4;
            case kVK_F5: return VgKey::F5; case kVK_F6: return VgKey::F6; case kVK_F7: return VgKey::F7; case kVK_F8: return VgKey::F8;
            case kVK_F9: return VgKey::F9; case kVK_F10: return VgKey::F10; case kVK_F11: return VgKey::F11; case kVK_F12: return VgKey::F12;
            case kVK_F13: return VgKey::F13; case kVK_F14: return VgKey::F14; case kVK_F15: return VgKey::F15; case kVK_F16: return VgKey::F16;
            case kVK_F17: return VgKey::F17; case kVK_F18: return VgKey::F18; case kVK_F19: return VgKey::F19; case kVK_F20: return VgKey::F20;
            case kVK_ISO_Section: return VgKey::Oem102;
            case 0x6E: return VgKey::Menu; case kVK_Help: return VgKey::Insert;
            case kVK_Home: return VgKey::Home; case kVK_PageUp: return VgKey::PageUp; case kVK_ForwardDelete: return VgKey::Delete;
            case kVK_End: return VgKey::End; case kVK_PageDown: return VgKey::PageDown;
            case kVK_LeftArrow: return VgKey::LeftArrow; case kVK_RightArrow: return VgKey::RightArrow;
            case kVK_DownArrow: return VgKey::DownArrow; case kVK_UpArrow: return VgKey::UpArrow;
            default: return VgKey::None;
        }
    }

    static VgModFlags mods(NSEventModifierFlags f) {
        VgModFlags m = VgModFlags::None;
        if (f & NSEventModifierFlagShift)   m |= VgModFlags::Shift;
        if (f & NSEventModifierFlagControl) m |= VgModFlags::Ctrl;
        if (f & NSEventModifierFlagOption)  m |= VgModFlags::Alt;
        if (f & NSEventModifierFlagCommand) m |= VgModFlags::Super;
        return m;
    }

    /// Returns true when VanGUI consumed the event.
    bool handle(NSEvent* event) {
        NSView* v = view;
        if (!v || event.window != v.window) return false;
        const NSEventType t = event.type;
        if (t == NSEventTypeLeftMouseDown || t == NSEventTypeRightMouseDown || t == NSEventTypeOtherMouseDown ||
            t == NSEventTypeLeftMouseUp || t == NSEventTypeRightMouseUp || t == NSEventTypeOtherMouseUp) {
            const NSInteger b = event.buttonNumber;
            if (b < 0 || b > 4) return false;
            push_mouse_pos(event, v);
            const bool down = t == NSEventTypeLeftMouseDown || t == NSEventTypeRightMouseDown || t == NSEventTypeOtherMouseDown;
            push(VgEvent::make_mouse_button(static_cast<VgMouseButton>(b), down));
            return get_current_context() && want_capture_mouse();
        }
        if (t == NSEventTypeMouseMoved || t == NSEventTypeLeftMouseDragged || t == NSEventTypeRightMouseDragged ||
            t == NSEventTypeOtherMouseDragged) {
            push_mouse_pos(event, v);
            return get_current_context() && want_capture_mouse();
        }
        if (t == NSEventTypeScrollWheel) {
            if (event.phase == NSEventPhaseCancelled) return false;
            double dx = event.scrollingDeltaX, dy = event.scrollingDeltaY;
            if (event.hasPreciseScrollingDeltas) { dx *= 0.01; dy *= 0.01; }   // trackpad: pixels -> lines
            else { dx *= 0.1; dy *= 0.1; }
            if (dx != 0.0 || dy != 0.0) push(VgEvent::make_mouse_wheel(static_cast<f32>(dx), static_cast<f32>(dy)));
            return get_current_context() && want_capture_mouse();
        }
        if (t == NSEventTypeKeyDown || t == NSEventTypeKeyUp) {
            if (event.isARepeat) return get_current_context() && want_capture_keyboard();
            if (const VgKey k = map_key(static_cast<int>(event.keyCode)); k != VgKey::None)
                push(VgEvent::make_key(k, t == NSEventTypeKeyDown, mods(event.modifierFlags)));
            return get_current_context() && want_capture_keyboard();
        }
        if (t == NSEventTypeFlagsChanged) {
            // Modifier keys only report "flags changed": derive up/down from the device-specific bits.
            const VgKey k = map_key(static_cast<int>(event.keyCode));
            NSEventModifierFlags mask = 0;
            switch (k) {
                case VgKey::LeftControl: mask = 0x0001; break;  case VgKey::RightControl: mask = 0x2000; break;
                case VgKey::LeftShift:   mask = 0x0002; break;  case VgKey::RightShift:   mask = 0x0004; break;
                case VgKey::LeftSuper:   mask = 0x0008; break;  case VgKey::RightSuper:   mask = 0x0010; break;
                case VgKey::LeftAlt:     mask = 0x0020; break;  case VgKey::RightAlt:     mask = 0x0040; break;
                default: return false;
            }
            push(VgEvent::make_key(k, (event.modifierFlags & mask) != 0, mods(event.modifierFlags)));
            return get_current_context() && want_capture_keyboard();
        }
        return false;
    }

    void push_mouse_pos(NSEvent* event, NSView* v) {
        NSPoint p = event.locationInWindow;
        if (event.window == nil) p = [v.window convertPointFromScreen:p];
        p = [v convertPoint:p fromView:nil];
        if (!v.isFlipped) p.y = v.bounds.size.height - p.y;
        if (event.subtype == NSEventSubtypeTabletPoint) add_mouse_source_event(VgMouseSource::Pen);
        push(VgEvent::make_mouse_move(static_cast<f32>(p.x), static_cast<f32>(p.y)));
    }

    void poll_gamepad() {
        GCController* c = GCController.current ?: GCController.controllers.firstObject;
        GCExtendedGamepad* gp = c ? c.extendedGamepad : nil;
        if (!gp) {
            if (pad_connected) { pad_connected = false; push(VgEvent::make_gamepad_connected(false)); }
            return;
        }
        if (!pad_connected) {
            pad_connected = true;
            pad_buttons.fill(false);
            pad_axes.fill(0.0f);
            push(VgEvent::make_gamepad_connected(true, 0));
        }
        auto button = [&](VgGamepadButton b, bool down) {
            const usize i = static_cast<usize>(b);
            if (pad_buttons[i] == down) return;
            pad_buttons[i] = down;
            push(VgEvent::make_gamepad_button(b, down));
        };
        button(VgGamepadButton::A, gp.buttonA.isPressed);
        button(VgGamepadButton::B, gp.buttonB.isPressed);
        button(VgGamepadButton::X, gp.buttonX.isPressed);
        button(VgGamepadButton::Y, gp.buttonY.isPressed);
        button(VgGamepadButton::LeftShoulder, gp.leftShoulder.isPressed);
        button(VgGamepadButton::RightShoulder, gp.rightShoulder.isPressed);
        button(VgGamepadButton::DPadUp, gp.dpad.up.isPressed);
        button(VgGamepadButton::DPadDown, gp.dpad.down.isPressed);
        button(VgGamepadButton::DPadLeft, gp.dpad.left.isPressed);
        button(VgGamepadButton::DPadRight, gp.dpad.right.isPressed);
        button(VgGamepadButton::Start, gp.buttonMenu.isPressed);
        if (gp.buttonOptions) button(VgGamepadButton::Back, gp.buttonOptions.isPressed);
        if (gp.buttonHome) button(VgGamepadButton::Guide, gp.buttonHome.isPressed);
        if (gp.leftThumbstickButton) button(VgGamepadButton::LeftStick, gp.leftThumbstickButton.isPressed);
        if (gp.rightThumbstickButton) button(VgGamepadButton::RightStick, gp.rightThumbstickButton.isPressed);
        // GameController's +y is up; VanGUI's is down.
        const std::array<f32, k_gamepad_axis_count> axes = {
            gp.leftThumbstick.xAxis.value, -gp.leftThumbstick.yAxis.value,
            gp.rightThumbstick.xAxis.value, -gp.rightThumbstick.yAxis.value,
            gp.leftTrigger.value, gp.rightTrigger.value,
        };
        for (usize i = 0; i < axes.size(); ++i) {
            if (axes[i] == pad_axes[i]) continue;
            pad_axes[i] = axes[i];
            push(VgEvent::make_gamepad_axis(static_cast<VgGamepadAxis>(i), std::clamp(axes[i], -1.0f, 1.0f)));
        }
    }
};

VgPlatformOSX::VgPlatformOSX() : impl_(std::make_unique<Impl>()) {}
VgPlatformOSX::~VgPlatformOSX() { shutdown(); }

bool VgPlatformOSX::init() {
    if (!view) return false;
    Impl& im = *impl_;
    NSView* v = (__bridge NSView*)view;
    im.view = v;
    im.time_base = Impl::now();

    auto pick = [](SEL private_sel, NSCursor* fallback) -> NSCursor* {
        return [NSCursor respondsToSelector:private_sel] ? [NSCursor performSelector:private_sel] : fallback;
    };
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Warc-performSelector-leaks"
    im.cursors[static_cast<usize>(VgMouseCursor::Arrow)] = [NSCursor arrowCursor];
    im.cursors[static_cast<usize>(VgMouseCursor::TextInput)] = [NSCursor IBeamCursor];
    im.cursors[static_cast<usize>(VgMouseCursor::Move)] = [NSCursor closedHandCursor];
    im.cursors[static_cast<usize>(VgMouseCursor::ResizeNS)] = pick(@selector(_windowResizeNorthSouthCursor), [NSCursor resizeUpDownCursor]);
    im.cursors[static_cast<usize>(VgMouseCursor::ResizeEW)] = pick(@selector(_windowResizeEastWestCursor), [NSCursor resizeLeftRightCursor]);
    im.cursors[static_cast<usize>(VgMouseCursor::ResizeNESW)] = pick(@selector(_windowResizeNorthEastSouthWestCursor), [NSCursor closedHandCursor]);
    im.cursors[static_cast<usize>(VgMouseCursor::ResizeNWSE)] = pick(@selector(_windowResizeNorthWestSouthEastCursor), [NSCursor closedHandCursor]);
#pragma clang diagnostic pop
    im.cursors[static_cast<usize>(VgMouseCursor::Hand)] = [NSCursor pointingHandCursor];
    im.cursors[static_cast<usize>(VgMouseCursor::NotAllowed)] = [NSCursor operationNotAllowedCursor];

    im.responder = [[VgKeyEventResponder alloc] initWithFrame:NSZeroRect];
    im.responder.owner = &im;
    [v addSubview:im.responder];

    im.observer = [VgAppObserver new];
    im.observer.owner = &im;
    [[NSNotificationCenter defaultCenter] addObserver:im.observer selector:@selector(onBecomeActive:)
                                                 name:NSApplicationDidBecomeActiveNotification object:nil];
    [[NSNotificationCenter defaultCenter] addObserver:im.observer selector:@selector(onResignActive:)
                                                 name:NSApplicationDidResignActiveNotification object:nil];

    const NSEventMask mask = NSEventMaskMouseMoved | NSEventMaskScrollWheel | NSEventMaskLeftMouseDown |
                             NSEventMaskLeftMouseUp | NSEventMaskLeftMouseDragged | NSEventMaskRightMouseDown |
                             NSEventMaskRightMouseUp | NSEventMaskRightMouseDragged | NSEventMaskOtherMouseDown |
                             NSEventMaskOtherMouseUp | NSEventMaskOtherMouseDragged | NSEventMaskKeyDown |
                             NSEventMaskKeyUp | NSEventMaskFlagsChanged;
    Impl* raw = &im;
    im.monitor = [NSEvent addLocalMonitorForEventsMatchingMask:mask handler:^NSEvent* _Nullable(NSEvent* event) {
        // Key events also reach the responder (text input): handle them there to avoid duplicates.
        if (event.type != NSEventTypeKeyDown && event.type != NSEventTypeKeyUp) raw->handle(event);
        return event;
    }];
    return true;
}

void VgPlatformOSX::shutdown() {
    if (!impl_) return;
    Impl& im = *impl_;
    if (im.monitor) { [NSEvent removeMonitor:im.monitor]; im.monitor = nil; }
    if (im.observer) { [[NSNotificationCenter defaultCenter] removeObserver:im.observer]; im.observer.owner = nullptr; im.observer = nil; }
    if (im.responder) { im.responder.owner = nullptr; [im.responder removeFromSuperview]; im.responder = nil; }
    if (im.cursor_hidden) { [NSCursor unhide]; im.cursor_hidden = false; }
    im.view = nil;
}

void VgPlatformOSX::new_frame() {
    impl_->events.clear();
    impl_->poll_gamepad();
}

std::span<const VgEvent> VgPlatformOSX::poll_events() { return impl_->events; }

VgVec2 VgPlatformOSX::get_display_size() {
    NSView* v = impl_->view;
    return v ? VgVec2{static_cast<f32>(v.bounds.size.width), static_cast<f32>(v.bounds.size.height)} : VgVec2{};
}

VgVec2 VgPlatformOSX::get_framebuffer_scale() {
    NSView* v = impl_->view;
    const f32 s = (v && v.window) ? static_cast<f32>(v.window.backingScaleFactor) : 1.0f;
    return {s, s};
}

f64 VgPlatformOSX::get_time_seconds() { return Impl::now() - impl_->time_base; }

void VgPlatformOSX::set_cursor(VgMouseCursor cursor) {
    if (!backend_may_change_cursor()) return;      // VgConfigFlags::NoMouseCursorChange
    Impl& im = *impl_;
    if (cursor == VgMouseCursor::None) {
        if (!im.cursor_hidden) { [NSCursor hide]; im.cursor_hidden = true; }
        im.cursor = cursor;
        return;
    }
    if (im.cursor_hidden) { [NSCursor unhide]; im.cursor_hidden = false; }
    const usize i = static_cast<usize>(cursor);
    NSCursor* desired = (i < im.cursors.size() && im.cursors[i]) ? im.cursors[i] : im.cursors[static_cast<usize>(VgMouseCursor::Arrow)];
    if (desired != NSCursor.currentCursor) [desired set];   // -set is costly; only on change
    im.cursor = cursor;
}

void VgPlatformOSX::set_clipboard_text(std::string_view text) {
    impl_->clipboard.assign(text.substr(0, 1u << 24));
    NSString* s = [[NSString alloc] initWithBytes:impl_->clipboard.data() length:impl_->clipboard.size() encoding:NSUTF8StringEncoding];
    if (!s) return;
    NSPasteboard* pb = [NSPasteboard generalPasteboard];
    [pb clearContents];
    [pb setString:s forType:NSPasteboardTypeString];
}

std::string_view VgPlatformOSX::get_clipboard_text() {
    NSPasteboard* pb = [NSPasteboard generalPasteboard];
    NSString* s = [pb stringForType:NSPasteboardTypeString];
    const char* utf8 = s ? s.UTF8String : nullptr;
    impl_->clipboard = utf8 ? utf8 : "";
    return impl_->clipboard;
}

void VgPlatformOSX::update_text_input(bool want_text, f32 ime_x, f32 ime_y) {
    Impl& im = *impl_;
    NSView* v = im.view;
    if (!want_text || !v || !v.window || !im.responder) return;
    const NSRect content = [v.window contentRectForFrameRect:v.window.frame];
    im.responder.imeRect = [v.window convertRectToScreen:NSMakeRect(ime_x, content.size.height - ime_y, 0, 0)];
}

} // namespace vg

// ---------------------------------------------------------------------------

@implementation VgKeyEventResponder

- (void)viewDidMoveToWindow { [self.window makeFirstResponder:self]; }
- (BOOL)acceptsFirstResponder { return YES; }

- (void)keyDown:(NSEvent*)event {
    if (!self.owner || !self.owner->handle(event)) [super keyDown:event];
    [self interpretKeyEvents:@[event]];      // produces insertText: for printable input / IME results
}

- (void)keyUp:(NSEvent*)event {
    if (!self.owner || !self.owner->handle(event)) [super keyUp:event];
}

- (void)insertText:(id)string replacementRange:(NSRange)replacementRange {
    (void)replacementRange;
    if (!self.owner) return;
    NSString* chars = [string isKindOfClass:[NSAttributedString class]] ? [string string] : (NSString*)string;
    // UTF-16 -> code points (surrogate pairs combined).
    const NSUInteger n = chars.length;
    for (NSUInteger i = 0; i < n && i < 256; ++i) {
        uint32_t c = [chars characterAtIndex:i];
        if (c >= 0xD800 && c <= 0xDBFF && i + 1 < n) {
            const uint32_t lo = [chars characterAtIndex:i + 1];
            if (lo >= 0xDC00 && lo <= 0xDFFF) { c = 0x10000u + ((c - 0xD800u) << 10) + (lo - 0xDC00u); ++i; }
        }
        if (c >= 32 && c != 127) self.owner->push(vg::VgEvent::make_char(c));
    }
}

- (void)doCommandBySelector:(SEL)selector { (void)selector; }   // keys are already handled as key events
- (nullable NSAttributedString*)attributedSubstringForProposedRange:(NSRange)r actualRange:(nullable NSRangePointer)a { (void)r; (void)a; return nil; }
- (NSUInteger)characterIndexForPoint:(NSPoint)p { (void)p; return 0; }
- (NSRect)firstRectForCharacterRange:(NSRange)r actualRange:(nullable NSRangePointer)a { (void)r; (void)a; return self.imeRect; }
- (BOOL)hasMarkedText { return NO; }
- (NSRange)markedRange { return NSMakeRange(NSNotFound, 0); }
- (NSRange)selectedRange { return NSMakeRange(NSNotFound, 0); }
- (void)setMarkedText:(id)s selectedRange:(NSRange)sr replacementRange:(NSRange)rr { (void)s; (void)sr; (void)rr; }
- (void)unmarkText {}
- (NSArray<NSAttributedStringKey>*)validAttributesForMarkedText { return @[]; }

@end

@implementation VgAppObserver
- (void)onBecomeActive:(NSNotification*)n { (void)n; if (self.owner) self.owner->push(vg::VgEvent::make_focus(true)); }
- (void)onResignActive:(NSNotification*)n { (void)n; if (self.owner) self.owner->push(vg::VgEvent::make_focus(false)); }
@end
