/* Modified for Eazy Compare on 2026-12-24. Based on WinMerge (https://winmerge.org/). */ #include "EazyCompareContextMenu.h"
#include "RegKey.h"
#include "LanguageSelect.h"
#include "../ShellExtension/Resource.h"
#include <shldisp.h>
#include <shlobj.h>
#include <exdisp.h>
#include <atlbase.h>
#include <Shlwapi.h>

/// Max. filecount to select
static const int MaxFileCount = 3;

/// Registry path to Eazy Compare
#define REGDIR _T("Software\\EazyCompare")
static const TCHAR f_RegDir[] = REGDIR;
static const TCHAR f_RegLocaleDir[] = REGDIR _T("\\Locale");
static const TCHAR f_RegSettingsDir[] = REGDIR _T("\\Settings");

/**
 * @name Registry valuenames.
 */
 /*@{*/
 /** Shell context menuitem enabled/disabled */
static const TCHAR f_RegValueEnabled[] = _T("ContextMenuEnabled");
/** 'Saved' path in advanced mode */
static const TCHAR f_FirstSelection[] = _T("FirstSelection");
/** 'Saved' path in advanced mode */
static const TCHAR f_SecondSelection[] = _T("SecondSelection");
/** Path to EazyCompare.exe */
static const TCHAR f_RegValuePath[] = _T("Executable");
/** Path to EazyCompare.exe, overwrites f_RegValuePath if present. */
static const TCHAR f_RegValuePriPath[] = _T("PriExecutable");
/** LanguageId */
static const TCHAR f_LanguageId[] = _T("LanguageId");
/** Recurse */
static const TCHAR f_Recurse[] = _T("Recurse");
/*@}*/

/** The menu is shown, with "Select Left Side", until the user turns it off in the options */
static const DWORD f_DefaultEnabled = EazyCompareContextMenu::EXT_ENABLED | EazyCompareContextMenu::EXT_ADVANCED;

/** @brief Short name of a file or folder for a menu text, with its folder if the clicked item has the same name. */
static std::wstring GetDisplayName(const std::wstring& path, const std::wstring& clicked)
{
	std::wstring name = path;
	while (name.length() > 3 && name.back() == '\\')
		name.pop_back();
	const std::wstring full = name;
	name = PathFindFileName(full.c_str());
	if (_wcsicmp(name.c_str(), PathFindFileName(clicked.c_str())) == 0 && full.length() > name.length() + 1)
		name = PathFindFileName(full.substr(0, full.length() - name.length() - 1).c_str()) + (L"\\" + name);
	if (name.length() > 40)
		name = name.substr(0, 24) + L"..." + name.substr(name.length() - 13);
	for (size_t i = 0; (i = name.find('&', i)) != std::wstring::npos; i += 2)
		name.insert(i, 1, '&'); // not a hot key
	return name;
}

/** @brief Is a file or folder gone? Network paths are not checked, because a missing server would block Explorer. */
static bool IsMissing(const std::wstring& path)
{
	if (PathIsNetworkPathW(path.c_str()))
		return false;
	const std::wstring full = path.length() >= MAX_PATH && path.compare(0, 4, L"\\\\?\\") != 0 ? L"\\\\?\\" + path : path;
	return GetFileAttributesW(full.c_str()) == INVALID_FILE_ATTRIBUTES;
}

/// Reads Eazy Compare path from registry
static BOOL GetEazyCompareDir(String &strDir)
{
	// The program is normally in the same folder as this menu
	HMODULE hModule = nullptr;
	TCHAR szProgram[MAX_PATH] = { 0 };
	if (GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCTSTR>(&GetEazyCompareDir), &hModule) &&
		GetModuleFileName(hModule, szProgram, MAX_PATH) != 0 && PathRemoveFileSpec(szProgram) && PathAppend(szProgram, _T("EazyCompare.exe")) && PathFileExists(szProgram))
	{
		strDir = szProgram;
		return TRUE;
	}

	CRegKeyEx reg;
	if (!reg.QueryRegUser(f_RegDir))
		return FALSE;

	// Try first reading debug/test value
	strDir = reg.ReadString(f_RegValuePriPath, _T(""));
	if (strDir.empty())
	{
		strDir = reg.ReadString(f_RegValuePath, _T(""));
		if (strDir.empty())
			return FALSE;
	}

	return TRUE;
}

/// Format commandline used to start Eazy Compare
static String FormatCmdLine(DWORD verb, const String &eazyComparePath,
		const std::vector<String>& paths, BOOL bAlterSubFolders)
{
	String strCommandline = eazyComparePath.empty() ? _T("") : _T("\"") + eazyComparePath + _T("\"");

	// Check if user wants to use context menu
	BOOL bSubfoldersByDefault = FALSE;
	CRegKeyEx reg;
	if (reg.OpenNoCreateWithAccess(HKEY_CURRENT_USER, f_RegSettingsDir, KEY_READ) == ERROR_SUCCESS)
		bSubfoldersByDefault = reg.ReadBool(f_Recurse, FALSE);

	if (bAlterSubFolders && !bSubfoldersByDefault)
		strCommandline += _T(" /r");
	else if (!bAlterSubFolders && bSubfoldersByDefault)
		strCommandline += _T(" /r");

	strCommandline += _T(" \"") + paths[0] + _T("\"");

	if (paths.size() > 1)
		strCommandline += _T(" \"") + paths[1] + _T("\"");

	if (paths.size() > 2)
		strCommandline += _T(" \"") + paths[2] + _T("\"");

	if (verb == EazyCompareContextMenu::CMD_COMPARE_AS)
		strCommandline += _T(" /show-compare-as-menu");

	return strCommandline;
}

// https://devblogs.microsoft.com/oldnewthing/20130318-00/?p=4933
static HRESULT FindDesktopFolderView(REFIID riid, void** ppv)
{
	HRESULT hr;
	CComPtr<IShellWindows> spShellWindows;
	if (FAILED(hr = spShellWindows.CoCreateInstance(CLSID_ShellWindows)))
		return hr;

	CComVariant vtLoc(CSIDL_DESKTOP);
	CComVariant vtEmpty;
	long lhwnd;
	CComPtr<IDispatch> spdisp;
	if (FAILED(hr = spShellWindows->FindWindowSW(
		&vtLoc, &vtEmpty,
		SWC_DESKTOP, &lhwnd, SWFO_NEEDDISPATCH, &spdisp)))
		return hr;

	CComPtr<IShellBrowser> spBrowser;
	if (FAILED(hr = CComQIPtr<IServiceProvider>(spdisp)->
		QueryService(SID_STopLevelBrowser,
			IID_PPV_ARGS(&spBrowser))))
		return hr;

	CComPtr<IShellView> spView;
	if (FAILED(hr = spBrowser->QueryActiveShellView(&spView)))
		return hr;

	return spView->QueryInterface(riid, ppv);
}

// https://gitlab.com/tortoisegit/tortoisegit/-/merge_requests/187
static HRESULT GetFolderView(IUnknown* pSite, IShellView** psv)
{
	CComPtr<IUnknown> site(pSite);
	CComPtr<IServiceProvider> serviceProvider;
	HRESULT hr;
	if (FAILED(hr = site.QueryInterface(&serviceProvider)))
		return hr;

	CComPtr<IShellBrowser> shellBrowser;
	if (FAILED(hr = serviceProvider->QueryService(SID_SShellBrowser, IID_PPV_ARGS(&shellBrowser))))
		return hr;

	return shellBrowser->QueryActiveShellView(psv);
}

// https://devblogs.microsoft.com/oldnewthing/20131118-00/?p=2643
// https://gitlab.com/tortoisegit/tortoisegit/-/merge_requests/187
static HRESULT GetFolderAutomationObject(IUnknown* pSite, REFIID riid, void** ppv)
{
	HRESULT hr;
	CComPtr<IShellView> spsv;
	if (FAILED(hr = GetFolderView(pSite, &spsv)))
	{
		if (FAILED(hr = FindDesktopFolderView(IID_PPV_ARGS(&spsv))))
			return hr;
	}

	CComPtr<IDispatch> spdispView;
	if (FAILED(hr = spsv->GetItemObject(SVGIO_BACKGROUND, IID_PPV_ARGS(&spdispView))))
		return hr;
	return spdispView->QueryInterface(riid, ppv);
}

// https://devblogs.microsoft.com/oldnewthing/20131118-00/?p=2643
// https://gitlab.com/tortoisegit/tortoisegit/-/merge_requests/187
static HRESULT ShellExecuteFromExplorer(
	IUnknown* pSite,
	PCWSTR pszFile,
	PCWSTR pszParameters = nullptr,
	PCWSTR pszDirectory = nullptr,
	PCWSTR pszOperation = nullptr,
	int nShowCmd = SW_SHOWNORMAL)
{
	HRESULT hr;
	CComPtr<IShellFolderViewDual> spFolderView;
	if (FAILED(hr = GetFolderAutomationObject(pSite, IID_PPV_ARGS(&spFolderView))))
		return hr;

	CComPtr<IDispatch> spdispShell;
	if (FAILED(hr = spFolderView->get_Application(&spdispShell)))
		return hr;

	// without this, the launched app is not moved to the foreground
	AllowSetForegroundWindow(ASFW_ANY);

	return CComQIPtr<IShellDispatch2>(spdispShell)
		->ShellExecute(CComBSTR(pszFile),
			CComVariant(pszParameters ? pszParameters : L""),
			CComVariant(pszDirectory ? pszDirectory : L""),
			CComVariant(pszOperation ? pszOperation : L""),
			CComVariant(nShowCmd));
}

static BOOL LaunchEazyCompare(DWORD verb, const String &eazyComparePath,
		const std::vector<String>& paths, BOOL bAlterSubFolders, IUnknown* pSite)
{
	if (pSite)
	{
		String strCommandLine = FormatCmdLine(verb, _T(""), paths, bAlterSubFolders);
		if (SUCCEEDED(ShellExecuteFromExplorer(pSite, eazyComparePath.c_str(), strCommandLine.c_str())))
			return TRUE;
	}

	String strCommandLine = FormatCmdLine(verb, eazyComparePath, paths, bAlterSubFolders);

	// Finally start a new Eazy Compare process
	BOOL retVal = FALSE;
	STARTUPINFO stInfo = { 0 };
	stInfo.cb = sizeof(STARTUPINFO);
	PROCESS_INFORMATION processInfo = { 0 };

	retVal = CreateProcess(NULL, (LPTSTR)strCommandLine.c_str(),
		NULL, NULL, FALSE, CREATE_DEFAULT_ERROR_MODE, NULL, NULL,
		&stInfo, &processInfo);

	if (retVal)
	{
		CloseHandle(processInfo.hThread);
		CloseHandle(processInfo.hProcess);
	}
	else if (GetLastError() == ERROR_ELEVATION_REQUIRED)
	{
		String strCommandLine = FormatCmdLine(verb, _T(""), paths, bAlterSubFolders);
		HINSTANCE hInstance = ShellExecute(nullptr, _T("runas"), eazyComparePath.c_str(), strCommandLine.c_str(), 0, SW_SHOWNORMAL);
		if (reinterpret_cast<intptr_t>(hInstance) < 32)
			return FALSE;
	}
	else
	{
		return FALSE;
	}

	return TRUE;
}

EazyCompareContextMenu::EazyCompareContextMenu(HINSTANCE hInstance)
	: m_hInstance(hInstance)
	, m_dwMenuState(MENU_HIDDEN)
	, m_dwContextMenuEnabled(f_DefaultEnabled)
	, m_langID(0)
	, m_pSite(nullptr)
{
	CRegKeyEx reg;
	if (reg.OpenNoCreateWithAccess(HKEY_CURRENT_USER, f_RegDir, KEY_READ) == ERROR_SUCCESS)
		m_dwContextMenuEnabled = reg.ReadDword(f_RegValueEnabled, f_DefaultEnabled);
}

bool EazyCompareContextMenu::UpdateMenuState(const std::vector<std::wstring>& paths)
{
	m_strPaths = paths;

	if (m_strPaths.empty())
	{
		m_dwMenuState = MENU_HIDDEN;
		return false;
	}

	// Check if user wants to use context menu
	// The key is not created here: the program imports settings if it has none yet
	CRegKeyEx reg;
	DWORD dwContextMenuEnabled = f_DefaultEnabled;
	m_strPreviousPaths[0].clear();
	m_strPreviousPaths[1].clear();
	const LONG result = reg.OpenNoCreateWithAccess(HKEY_CURRENT_USER, f_RegDir, KEY_READ);
	if (result == ERROR_SUCCESS)
	{
		dwContextMenuEnabled = reg.ReadDword(f_RegValueEnabled, f_DefaultEnabled);
		m_strPreviousPaths[0] = reg.ReadString(f_FirstSelection, _T("")).c_str();
		m_strPreviousPaths[1] = reg.ReadString(f_SecondSelection, _T("")).c_str();
	}
	else if (result != ERROR_FILE_NOT_FOUND)
	{
		m_dwMenuState = MENU_HIDDEN;
		return false;
	}
	// Forget a left side that was deleted or moved, or that is the clicked item itself
	if (!m_strPreviousPaths[1].empty() && (IsMissing(m_strPreviousPaths[1]) || (!paths.empty() && _wcsicmp(m_strPreviousPaths[1].c_str(), paths[0].c_str()) == 0)))
		m_strPreviousPaths[1].clear();
	if (!m_strPreviousPaths[0].empty() && (IsMissing(m_strPreviousPaths[0]) || (!paths.empty() && _wcsicmp(m_strPreviousPaths[0].c_str(), paths[0].c_str()) == 0)))
	{
		m_strPreviousPaths[0].clear();
		m_strPreviousPaths[1].clear();
	}

	if (dwContextMenuEnabled & EXT_ENABLED) // Context menu enabled
	{
		// Check if advanced menuitems enabled
		if ((dwContextMenuEnabled & EXT_ADVANCED) == 0)
		{
			m_dwMenuState = MENU_SIMPLE;
		}
		else
		{
			if (m_strPaths.size() == 1 && m_strPreviousPaths[0].empty())
				m_dwMenuState = MENU_ONESEL_NOPREV;
			else if (m_strPaths.size() == 1 && !m_strPreviousPaths[0].empty() && m_strPreviousPaths[1].empty())
				m_dwMenuState = MENU_ONESEL_PREV;
			else if (m_strPaths.size() == 1 && !m_strPreviousPaths[0].empty() && !m_strPreviousPaths[1].empty())
				m_dwMenuState = MENU_ONESEL_TWO_PREV;
			else if (m_strPaths.size() == 2)
				m_dwMenuState = MENU_TWOSEL;
			else if (m_strPaths.size() >= 3)
				m_dwMenuState = MENU_THREESEL;
		}
	}
	else
	{
		m_dwMenuState = MENU_HIDDEN;
	}
	return true;
}

/** @brief Text from the resources, with each %s replaced by a name. */
std::wstring EazyCompareContextMenu::FormatText(UINT id, const std::vector<std::wstring>& names) const
{
	std::wstring text = GetResourceString(id);
	size_t pos = 0;
	for (const auto& name : names)
	{
		if ((pos = text.find(L"%s", pos)) == std::wstring::npos)
			break;
		text.replace(pos, 2, name);
		pos += name.length();
	}
	return text;
}

std::vector<MenuItem> EazyCompareContextMenu::GetMenuItemList() const
{
	std::vector<MenuItem> list;
	list.reserve(3);
	bool isdir = m_strPaths.empty() ? false : !!PathIsDirectory(m_strPaths[0].c_str());
	bool enabled = (m_strPaths.size() <= MaxFileCount);
	int icon = isdir ? IDI_EAZYCOMPAREDIR : IDI_EAZYCOMPARE;
	const int selectLeft = isdir ? IDS_SELECT_LEFT_FOLDER : IDS_SELECT_LEFT;

	switch (m_dwMenuState)
	{
	case MENU_HIDDEN:
		break;

	case MENU_SIMPLE:
		list.push_back({ enabled, icon, CMD_COMPARE, IDS_CONTEXT_MENU, GetResourceString(IDS_CONTEXT_MENU) });
		break;

		// No items selected earlier
		// Select item as first item to compare
	case MENU_ONESEL_NOPREV:
		list.push_back({ enabled, icon, CMD_SELECT_LEFT, selectLeft, GetResourceString(selectLeft) });
		list.push_back({ enabled, icon, CMD_COMPARE_ELLIPSIS, IDS_COMPARE_ELLIPSIS, GetResourceString(IDS_COMPARE_ELLIPSIS) });
		break;

		// One item selected earlier:
		// Allow re-selecting first item or selecting second item
	case MENU_ONESEL_PREV:
		list.push_back({ enabled, icon, CMD_COMPARE, IDS_COMPARE_WITH, FormatText(IDS_COMPARE_WITH, { GetDisplayName(m_strPreviousPaths[0], m_strPaths[0]) }) });
		if ((m_dwContextMenuEnabled & EXT_COMPARE_AS) != 0 && !isdir)
			list.push_back({ enabled, icon, CMD_COMPARE_AS, IDS_COMPARE_AS, GetResourceString(IDS_COMPARE_AS) });
		list.push_back({ enabled, icon, CMD_SELECT_MIDDLE, IDS_SELECT_MIDDLE, GetResourceString(IDS_SELECT_MIDDLE) });
		list.push_back({ enabled, icon, CMD_RESELECT_LEFT, selectLeft, GetResourceString(selectLeft) });
		break;

		// Two items are selected earlier:
		// Allow re-selecting first item or selecting second item
	case MENU_ONESEL_TWO_PREV:
		list.push_back({ enabled, icon, CMD_COMPARE, IDS_COMPARE_WITH_TWO, FormatText(IDS_COMPARE_WITH_TWO, { GetDisplayName(m_strPreviousPaths[0], m_strPaths[0]), GetDisplayName(m_strPreviousPaths[1], m_strPaths[0]) }) });
		if ((m_dwContextMenuEnabled & EXT_COMPARE_AS) != 0 && !isdir)
			list.push_back({ enabled, icon, CMD_COMPARE_AS, IDS_COMPARE_AS, GetResourceString(IDS_COMPARE_AS) });
		list.push_back({ enabled, icon, CMD_RESELECT_LEFT, selectLeft, GetResourceString(selectLeft) });
		break;

		// Two items selected
		// Select both items for compare
	case MENU_TWOSEL:
	case MENU_THREESEL:
	default:
		list.push_back({ enabled, icon, CMD_COMPARE, IDS_COMPARE, GetResourceString(IDS_COMPARE) });
		if ((m_dwContextMenuEnabled & EXT_COMPARE_AS) != 0 && !isdir)
			list.push_back({ enabled, icon, CMD_COMPARE_AS, IDS_COMPARE_AS, GetResourceString(IDS_COMPARE_AS) });
		break;
	}
	return list;
}

/// Runs Eazy Compare with given paths
HRESULT EazyCompareContextMenu::InvokeCommand(DWORD verb)
{
	CRegKeyEx reg;
	String strEazyComparePath;
	BOOL bCompare = FALSE;
	BOOL bAlterSubFolders = FALSE;

	// Read Eazy Compare location from registry
	if (!GetEazyCompareDir(strEazyComparePath))
		return S_FALSE;

	// Check that file we are trying to execute exists
	if (!PathFileExists(strEazyComparePath.c_str()))
		return S_FALSE;

	if (verb == CMD_COMPARE || verb == CMD_COMPARE_AS)
	{
		bCompare = TRUE;
		switch (m_dwMenuState)
		{
		case MENU_ONESEL_PREV:
			m_strPaths.resize(2);
			m_strPaths[1] = m_strPaths[0];
			m_strPaths[0] = m_strPreviousPaths[0];

			// Forget previous selection
			if (reg.Open(HKEY_CURRENT_USER, f_RegDir) == ERROR_SUCCESS)
			{
				reg.WriteString(f_FirstSelection, _T(""));
				reg.WriteString(f_SecondSelection, _T(""));
			}
			break;

		case MENU_ONESEL_TWO_PREV:
			m_strPaths.resize(3);
			m_strPaths[2] = m_strPaths[0];
			m_strPaths[0] = m_strPreviousPaths[0];
			m_strPaths[1] = m_strPreviousPaths[1];

			// Forget previous selection
			if (reg.Open(HKEY_CURRENT_USER, f_RegDir) == ERROR_SUCCESS)
			{
				reg.WriteString(f_FirstSelection, _T(""));
				reg.WriteString(f_SecondSelection, _T(""));
			}
			break;

		case MENU_TWOSEL:
		case MENU_THREESEL:
			// "Compare" - compare m_strPaths
			m_strPreviousPaths[0].erase();
			m_strPreviousPaths[1].erase();
			break;
		}
	}
	else if (verb == CMD_COMPARE_ELLIPSIS)
	{
		// "Compare..." - user wants to compare this single item and open Eazy Compare
		m_strPaths.resize(1);
		bCompare = TRUE;
	}
	else if (verb == CMD_SELECT_LEFT)
	{
		// Select Left
		m_strPreviousPaths[0] = m_strPaths[0];
		if (reg.Open(HKEY_CURRENT_USER, f_RegDir) == ERROR_SUCCESS)
			reg.WriteString(f_FirstSelection, m_strPreviousPaths[0].c_str());
	}
	else if (verb == CMD_SELECT_MIDDLE)
	{
		// Select Middle
		m_strPreviousPaths[1] = m_strPaths[0];
		if (reg.Open(HKEY_CURRENT_USER, f_RegDir) == ERROR_SUCCESS)
			reg.WriteString(f_SecondSelection, m_strPreviousPaths[1].c_str());
	}
	else if (verb == CMD_RESELECT_LEFT)
	{
		// Re-select Left
		m_strPreviousPaths[0] = m_strPaths[0];
		m_strPreviousPaths[1].clear();
		if (reg.Open(HKEY_CURRENT_USER, f_RegDir) == ERROR_SUCCESS)
		{
			reg.WriteString(f_FirstSelection, m_strPreviousPaths[0].c_str());
			reg.WriteString(f_SecondSelection, _T(""));
		}
	}
	else
		return E_INVALIDARG;

	if (bCompare == FALSE)
		return S_FALSE;

	if ((GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0)
		bAlterSubFolders = TRUE;

	return LaunchEazyCompare(verb, strEazyComparePath, m_strPaths, bAlterSubFolders, m_pSite) ? S_OK : S_FALSE;
}

/**
 * @brief Load a string from resource.
 * @param [in] Resource string ID.
 * @return String loaded from resource.
 */
std::wstring EazyCompareContextMenu::GetResourceString(UINT id) const
{
	if (!s_pLang)
		s_pLang = new CLanguageSelect();
	if (m_langID == 0)
	{
		CRegKeyEx reg;
		if (reg.OpenNoCreateWithAccess(HKEY_CURRENT_USER, f_RegLocaleDir, KEY_READ) == ERROR_SUCCESS)
			m_langID = static_cast<LANGID>(reg.ReadDword(f_LanguageId, m_langID));
	}
	if (s_pLang->GetLangId() != m_langID)
	{
		TCHAR szFileName[1024] = {0};
		GetModuleFileName(m_hInstance, szFileName, sizeof(szFileName) / sizeof(TCHAR));
		PathRemoveFileSpec(szFileName);
		String languagesFolder = String(szFileName) + _T("\\Languages\\ShellExtension");
		s_pLang->LoadLanguageFile(m_langID, languagesFolder);
	}
	return s_pLang->GetResourceString(m_hInstance, id);
}
