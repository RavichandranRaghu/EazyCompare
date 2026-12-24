/* Modified for Eazy Compare on 2026-12-24. Based on WinMerge (https://winmerge.org/). */ // SPDX-License-Identifier: MIT
// Based on code from https://github.com/microsoft/AppModelSamples/tree/master/Samples/SparsePackages
// dllmain.cpp : Defines the entry point for the DLL application.
#include "pch.h"
#include <wrl/module.h>
#include <wrl/implements.h>
#include <wrl/client.h>
#include <shobjidl_core.h>
#include <wil/resource.h>
#include <wil/win32_helpers.h>
#include <string>
#include <vector>
#include <sstream>
#include <memory>
#include <algorithm>
#include <Shlwapi.h>
#include <ExDisp.h>
#include <ShlObj.h>
#include "../Common/EazyCompareContextMenu.h"
#include "resource.h"

#pragma comment(lib, "shlwapi.lib")

using namespace Microsoft::WRL;

BOOL APIENTRY DllMain( HMODULE hModule,
                       DWORD  ul_reason_for_call,
                       LPVOID lpReserved
                     )
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

class EazyCompareExplorerCommandBase : public RuntimeClass<RuntimeClassFlags<WinRtClassicComMix>, IExplorerCommand, IObjectWithSite>
{
public:
    EazyCompareExplorerCommandBase(EazyCompareContextMenu* pContextMenu) : m_pContextMenu(pContextMenu) {}
    virtual const wchar_t* Title() = 0;
    virtual const EXPCMDFLAGS Flags() { return ECF_DEFAULT; }
    virtual const EXPCMDSTATE State(_In_opt_ IShellItemArray* selection) { return ECS_ENABLED; }
    virtual const int IconId(_In_opt_ IShellItemArray* selection) { return 0; }
    virtual const int Verb() { return 0; }

    // IExplorerCommand
    IFACEMETHODIMP GetTitle(_In_opt_ IShellItemArray* items, _Outptr_result_nullonfailure_ PWSTR* name)
    {
        *name = nullptr;
        auto title = wil::make_cotaskmem_string_nothrow(Title());
        RETURN_IF_NULL_ALLOC(title);
        *name = title.release();
        return S_OK;
    }
    IFACEMETHODIMP GetIcon(_In_opt_ IShellItemArray* items, _Outptr_result_nullonfailure_ PWSTR* icon)
    {
        const int id = IconId(items);
        if (id == 0)
        {
            *icon = nullptr;
            return E_NOTIMPL;
        }
        auto modulefilename = wil::GetModuleFileNameW(wil::GetModuleInstanceHandle());
        std::wstring path = modulefilename.get() + std::wstring(L",-") + std::to_wstring(id);
        return SHStrDupW(path.c_str(), icon);
    }
    IFACEMETHODIMP GetToolTip(_In_opt_ IShellItemArray*, _Outptr_result_nullonfailure_ PWSTR* infoTip)
    {
        *infoTip = nullptr;
        return E_NOTIMPL;
    }
    IFACEMETHODIMP GetCanonicalName(_Out_ GUID* guidCommandName)
    {
        *guidCommandName = GUID_NULL;
        return S_OK;
    }
    IFACEMETHODIMP GetState(_In_opt_ IShellItemArray* selection, _In_ BOOL okToBeSlow, _Out_ EXPCMDSTATE* cmdState)
    {
        *cmdState = State(selection);
        return S_OK;
    }
    IFACEMETHODIMP Invoke(_In_opt_ IShellItemArray* selection, _In_opt_ IBindCtx*) noexcept try
    {
        return SUCCEEDED(m_pContextMenu->InvokeCommand(Verb())) ? S_OK : E_FAIL;
    }
    CATCH_RETURN();

    IFACEMETHODIMP GetFlags(_Out_ EXPCMDFLAGS* flags)
    {
        *flags = Flags();
        return S_OK;
    }
    IFACEMETHODIMP EnumSubCommands(_COM_Outptr_ IEnumExplorerCommand** enumCommands)
    {
        *enumCommands = nullptr;
        return E_NOTIMPL;
    }

    // IObjectWithSite
    IFACEMETHODIMP SetSite(_In_ IUnknown* site) noexcept { m_site = site; m_pContextMenu->SetSite(site); return S_OK; }
    IFACEMETHODIMP GetSite(_In_ REFIID riid, _COM_Outptr_ void** site) noexcept { return m_site.CopyTo(riid, site); }

protected:

    // code from https://github.com/microsoft/terminal/blob/main/src/cascadia/ShellExtension/OpenTerminalHere.cpp
    HRESULT GetBestLocationFromSelectionOrSite(IShellItemArray* psiArray, IShellItem** location) const noexcept
    {
        ComPtr<IShellItem> psi;
        if (psiArray)
        {
            DWORD count{};
            RETURN_IF_FAILED(psiArray->GetCount(&count));
            if (count) // Sometimes we get an array with a count of 0. Fall back to the site chain.
            {
                RETURN_IF_FAILED(psiArray->GetItemAt(0, &psi));
            }
        }

        if (!psi)
        {
            RETURN_IF_FAILED(GetLocationFromSite(&psi));
        }

        RETURN_HR_IF(S_FALSE, !psi);
        RETURN_IF_FAILED(psi.CopyTo(location));
        return S_OK;
    }

    HRESULT GetLocationFromSite(IShellItem** location) const noexcept
    {
        wil::assign_null_to_opt_param(location);
        if (!m_site)
            return S_FALSE;
        ComPtr<IServiceProvider> serviceProvider;
        RETURN_IF_FAILED(m_site.As<IServiceProvider>(&serviceProvider));
        ComPtr<IFolderView> folderView;
        RETURN_IF_FAILED(serviceProvider->QueryService<IFolderView>(SID_SFolderView, &folderView));
        RETURN_IF_FAILED(folderView->GetFolder(IID_PPV_ARGS(location)));
        return S_OK;
    }

    std::vector<std::wstring> GetPaths(_In_opt_ IShellItemArray* selection)
    {
        std::vector<std::wstring> paths;
        DWORD dwNumItems = 0;
        if (!selection)
        {
            ComPtr<IShellItem> psi;
            if (SUCCEEDED(GetBestLocationFromSelectionOrSite(selection, &psi)))
            {
                wil::unique_cotaskmem_string pszFilePath;
                if (SUCCEEDED(psi->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath)))
                {
                    std::wstring path = pszFilePath.get();
                    if (!path.empty())
                        paths.push_back(path);
                }
            }
        }
        else
        {
            /// Max. filecount to select
            constexpr DWORD MaxFileCount = 3u;
            selection->GetCount(&dwNumItems);
            for (DWORD i = 0; i < (std::min)(MaxFileCount + 1, dwNumItems); ++i)
            {
                ComPtr<IShellItem> psi;
                wil::unique_cotaskmem_string pszFilePath;
                if (SUCCEEDED(selection->GetItemAt(i, &psi)) &&
                    SUCCEEDED(psi->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath)))
                {
                    paths.push_back(pszFilePath.get());
                }
            }
        }
        return paths;
    }
    EazyCompareContextMenu* m_pContextMenu;
    ComPtr<IUnknown> m_site;
};

class __declspec(uuid("90340779-F37E-468E-9728-A2593498ED32")) EazyCompareFileDirExplorerCommandHandler : public EazyCompareExplorerCommandBase
{
public:
    EazyCompareFileDirExplorerCommandHandler()
        : m_contextMenu(wil::GetModuleInstanceHandle())
        , EazyCompareExplorerCommandBase(&m_contextMenu)
    {
    }
    // Windows 11 shows one line for each program. It is the next step: select the left side, or compare with it.
    // Windows can ask for the title before the state, so the selection is read here too.
    IFACEMETHODIMP GetTitle(_In_opt_ IShellItemArray* items, _Outptr_result_nullonfailure_ PWSTR* name)
    {
        *name = nullptr;
        m_contextMenu.UpdateMenuState(GetPaths(items));
        const auto list = m_contextMenu.GetMenuItemList();
        std::wstring title = list.empty() ? L"Eazy Compare" : list[0].text;
        // This menu has no underlined letters. A name with && keeps one &.
        for (size_t pos = 0; (pos = title.find(L'&', pos)) != std::wstring::npos; )
        {
            title.erase(pos, 1);
            if (pos < title.length() && title[pos] == L'&')
                ++pos;
        }
        return SHStrDupW(title.c_str(), name);
    }
    const wchar_t* Title() override { return L"Eazy Compare"; }
    const int IconId(_In_opt_ IShellItemArray* selection) override
    {
        auto paths = GetPaths(selection);
        if (paths.size() > 0 && PathIsDirectory(paths[0].c_str()))
            return IDI_EAZYCOMPAREDIR;
        return IDI_EAZYCOMPARE;
    }
    const int Verb() override
    {
        const auto list = m_contextMenu.GetMenuItemList();
        return list.empty() ? EazyCompareContextMenu::CMD_COMPARE : list[0].verb;
    }
    const EXPCMDSTATE State(_In_opt_ IShellItemArray* selection) override
    {
        auto paths = GetPaths(selection);
        if (paths.size() > 3)
            return ECS_DISABLED;
        m_contextMenu.UpdateMenuState(paths);
        if (m_contextMenu.GetMenuState() == EazyCompareContextMenu::MENU_HIDDEN)
        {
            return ECS_HIDDEN;
        }
        return ECS_ENABLED;
    }
private:
    EazyCompareContextMenu m_contextMenu;
};

CoCreatableClass(EazyCompareFileDirExplorerCommandHandler)

CoCreatableClassWrlCreatorMapInclude(EazyCompareFileDirExplorerCommandHandler)


STDAPI DllGetActivationFactory(_In_ HSTRING activatableClassId, _COM_Outptr_ IActivationFactory** factory)
{
    return Module<ModuleType::InProc>::GetModule().GetActivationFactory(activatableClassId, factory);
}

STDAPI DllCanUnloadNow()
{
    return Module<InProc>::GetModule().GetObjectCount() == 0 ? S_OK : S_FALSE;
}

STDAPI DllGetClassObject(_In_ REFCLSID rclsid, _In_ REFIID riid, _COM_Outptr_ void** instance)
{
    return Module<InProc>::GetModule().GetClassObject(rclsid, riid, instance);
}
