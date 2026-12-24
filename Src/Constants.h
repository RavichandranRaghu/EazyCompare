/* Modified for Eazy Compare on 2026-12-23. Based on WinMerge (https://winmerge.org/). */ /** 
 * @file Constants.h
 *
 * @brief Eazy Compare constants, URLs, paths etc.
 *
 */
#pragma once

#include "utils/ctchar.h"

/** @brief URL for hyperlink in About-dialog. */
inline const tchar_t EazyCompareURL[] = _T("https://github.com/RavichandranRaghu/EazyCompare");

/** @brief User guide. The help locations below are headings in it. */
inline const tchar_t GuideURL[] = _T("https://github.com/RavichandranRaghu/EazyCompare/blob/main/Docs/USER-GUIDE.md");

/** @brief URL to translations page in internet. */
inline const tchar_t TranslationsUrl[] = _T("https://github.com/RavichandranRaghu/EazyCompare/tree/main/Translations");

/** @brief URL of the GPL license. */
inline const tchar_t LicenceUrl[] = _T("http://www.gnu.org/licenses/gpl-2.0.html");

/** @brief Contributors list. */
inline const tchar_t ContributorsPath[] = _T("Docs\\Users\\Contributors.txt");

/** @brief List of changes in each version. */
inline const tchar_t ChangesURL[] = _T("https://github.com/RavichandranRaghu/EazyCompare/blob/main/Docs/CHANGES.md");

/** @brief GPL Licence local file name. */
inline const tchar_t LicenseFile[] = _T("Copying");

/** @brief Eazy Compare folder in My Folders-folder. */
inline const tchar_t EazyCompareUserDataFolder[] = _T("EazyCompare");

/** @brief Registry dir and user folder of Eazy Compare, read once to import settings. */
inline const tchar_t WinMergeRegDir[] = _T("Software\\Thingamahoochie\\WinMerge");
inline const tchar_t WinMergeOriginalUserDataFolder[] = _T("WinMerge");

/** @brief Temp folder name prefix for Eazy Compare temp folders. */
inline const tchar_t TempFolderPrefix[] = _T("EazyCompare_TEMP_");

/** @brief registry dir to Eazy Compare */
inline const tchar_t RegDir[] = _T("Software\\EazyCompare");

/** @brief Location for file compare specific help to open. */
inline const tchar_t OptionsHelpLocation[] = _T("#options");

/** @brief Location for folder compare specific help to open. */
inline const tchar_t DirViewHelpLocation[] = _T("#folders");

/** @brief Location for Open-dialog specific help to open. */
inline const tchar_t OpenDlgHelpLocation[] = _T("#first-comparison");

/** @brief Location for plugins specific help to open. */
inline const tchar_t PluginsHelpLocation[] = _T("#plugins");

/** @brief Location for file compare specific help to open. */
inline const tchar_t MergeViewHelpLocation[] = _T("#reading-the-result");

/** @brief Location for hex compare specific help to open. */
inline const tchar_t HexMergeViewHelpLocation[] = _T("#binary-files-pictures-and-web-pages");

/** @brief Location for image compare specific help to open. */
inline const tchar_t ImgMergeFrameHelpLocation[] = _T("#binary-files-pictures-and-web-pages");

/** @brief Location for Webpage compare specific help to open. */
inline const tchar_t WebPageDiffFrameHelpLocation[] = _T("#binary-files-pictures-and-web-pages");

/** @brief Location for command line help to open. */
inline const tchar_t CommandLineHelpLocation[] = _T("#command-line");

/** @brief Location for filters specific help to open. */
inline const tchar_t FilterHelpLocation[] = _T("#filters");

/** @brief Location for display line filter specific help to open. */
inline const tchar_t DisplayLineFilterHelpLocation[] = _T("#filters");

/** @brief Location for display folder filter specific help to open. */
inline const tchar_t DisplayFolderFilterHelpLocation[] = _T("#filter-a-folder-comparison");
