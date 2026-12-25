// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace FactoryNetwork {
// User-selected factory AP credentials. These are public defaults, NOT an
// identity/authentication secret. Use setup/recovery only in trusted vicinity.
static constexpr char Ssid[]="MagicCube";
static constexpr char Password[]="88888888";
static_assert(sizeof(Password)-1>=8,"WPA2 requires at least eight characters");
}
