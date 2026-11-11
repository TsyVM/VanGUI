// =============================================================================
// VanGUI 2.0 — KeyInput
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Context-scoped action bindings built on VgKey/VgModFlags. Backends only feed
// ordinary key events; this layer turns them into named actions, supports
// runtime rebinding and serializes chords ("Ctrl+Shift+S") for menus.
//
//   vg::keyinput_bind("file.save", vg::VgKey::S, vg::VgModFlags::Ctrl);
//   if (vg::keyinput_pressed("file.save")) save();
// =============================================================================
#pragma once

#include "vangui/core/vg_input_types.h"

#include <string>
#include <string_view>

namespace vg {

/// Removes every binding and context (keeps the implicit global context).
VG_API void keyinput_clear();

/// Binds (or updates) an action in `context`. The default "global" context is
/// active everywhere; a pushed context also activates its own bindings, and
/// its bindings win over a global binding with the same chord.
VG_API bool keyinput_bind(std::string_view action, VgKey key,
                          VgModFlags mods = VgModFlags::None,
                          std::string_view context = "global");

/// Parses "Ctrl+Shift+S" (modifiers are optional, key names are the same ones
/// used by keyinput_chord_to_string) and binds it.
VG_API bool keyinput_bind_chord(std::string_view action, std::string_view chord,
                                std::string_view context = "global");

/// Binds an action to a controller button. An action keeps its keyboard chord
/// and its controller button side by side ("confirm" = Enter or Pad A).
/// Controller bindings ignore modifiers and use the pressed/released edges.
VG_API bool keyinput_bind_gamepad(std::string_view action, VgGamepadButton button,
                                  std::string_view context = "global");

/// Removes matching bindings. An empty context removes the action everywhere.
VG_API bool keyinput_unbind(std::string_view action, std::string_view context = {});
/// Removes only the controller half of a binding.
VG_API bool keyinput_unbind_gamepad(std::string_view action, std::string_view context = "global");
/// Keyboard repeat for keyinput_pressed() (on by default).
VG_API bool keyinput_set_repeat(std::string_view action, bool allow_repeat,
                                std::string_view context = "global");

/// True on the frame the chord or pad button was pressed. Keys repeat while
/// held (see keyinput_set_repeat); pads fire on the press edge. pressed()
/// needs exactly the bound modifiers, down() needs at least them. A modifier
/// can itself be the bound key ("sprint" = LeftShift). Nothing fires while a
/// rebinding capture is in progress.
VG_API VG_NODISCARD bool keyinput_pressed(std::string_view action);
VG_API VG_NODISCARD bool keyinput_released(std::string_view action);
VG_API VG_NODISCARD bool keyinput_down(std::string_view action);

/// -1 / +1 from two bound actions plus one controller axis (LeftX by
/// default; pass LeftY for up/down, or VgGamepadAxis::COUNT for keys only).
VG_API VG_NODISCARD f32 keyinput_axis(std::string_view negative,
                                      std::string_view positive,
                                      VgGamepadAxis stick = VgGamepadAxis::LeftX);
/// Left stick X (vertical=false) or Y (vertical=true), deadzoned.
VG_API VG_NODISCARD f32 keyinput_gamepad_axis(bool vertical = false);
/// Left (right=false) or right trigger, 0..1.
VG_API VG_NODISCARD f32 keyinput_gamepad_trigger(bool right = false);

/// Context stack used by menus, modal dialogs or a game layer.
VG_API void keyinput_push_context(std::string_view context);
VG_API void keyinput_pop_context();
VG_API VG_NODISCARD std::string_view keyinput_context() noexcept;

/// Starts rebinding capture from the next frame on. The next key chord (or a
/// lone modifier, bound on release) replaces the keyboard half of `action`; a
/// controller button replaces the controller half. Escape cancels.
VG_API bool keyinput_capture_next(std::string_view action,
                                  std::string_view context = {});
VG_API VG_NODISCARD bool keyinput_capturing() noexcept;
VG_API VG_NODISCARD std::string_view keyinput_capturing_action() noexcept;
VG_API void keyinput_cancel_capture();

VG_API VG_NODISCARD std::string keyinput_chord_to_string(VgKey key, VgModFlags mods);
VG_API VG_NODISCARD bool keyinput_chord_from_string(std::string_view chord,
                                                    VgKey* key, VgModFlags* mods);
/// Display string: "Ctrl+S", "Pad A" or "Ctrl+S / Pad A"; "" when unbound.
VG_API VG_NODISCARD std::string keyinput_binding_chord(std::string_view action);
VG_API VG_NODISCARD i32 keyinput_binding_count() noexcept;

/// Action id already using the same chord in an active context, or "".
VG_API VG_NODISCARD std::string keyinput_conflict(std::string_view action);

/// Persists every binding ("context|action = Ctrl+S, Pad A" per line).
VG_API VG_NODISCARD std::string keyinput_save_to_string();
/// Loads bindings saved by keyinput_save_to_string(); malformed lines are
/// skipped. Returns the number of bindings loaded.
VG_API i32 keyinput_load_from_string(std::string_view text, bool replace = true);

} // namespace vg
