// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_owners.h: the owners of reddo. The build of reddo includes this file ahead of each source (platform_places.h)
#ifndef REDDO_OWNERS_H
#define REDDO_OWNERS_H

// clang-format off
#define PLATFORM_OWNERS_OWN(owner_)                                                 \
    owner_(g_skeleton_owner, "reddo_skeleton")                                        \
    owner_(g_game_editor_owner, "reddo_game_editor")                                  \
    owner_(g_reddo_owner, "reddo")
// clang-format on

#endif
