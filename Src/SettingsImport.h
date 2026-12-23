/**
 * @file  SettingsImport.h
 *
 * @brief One-time import of WinMerge settings into Eazy Compare.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

namespace SettingsImport
{

/**
 * @brief Copy WinMerge settings the first time Eazy Compare runs.
 * WinMerge's own settings are only read. Colors and fonts are not
 * imported, so that the Eazy Compare theme is used.
 * @return true if settings were imported.
 */
bool ImportWinMergeSettingsOnce();

}
