/* Modified for Eazy Compare on 2026-12-24. Based on WinMerge (https://winmerge.org/). */ /////////////////////////////////////////////////////////////////////////////
//    License (GPLv2+):
//    This program is free software; you can redistribute it and/or modify
//    it under the terms of the GNU General Public License as published by
//    the Free Software Foundation; either version 2 of the License, or (at
//    your option) any later version.
//
//    This program is distributed in the hope that it will be useful, but
//    WITHOUT ANY WARRANTY; without even the implied warranty of
//    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//    GNU General Public License for more details.
//
//    You should have received a copy of the GNU General Public License
//    along with this program; if not, write to the Free Software
//    Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
/////////////////////////////////////////////////////////////////////////////
// Look at http://www.codeproject.com/shell/ for excellent guide
// to Windows Shell programming by Michael Dunn.
/**
 * @file  EazyCompareShell.h
 *
 * @brief Declaration file for ShellExtension class
 */

#pragma once

#include <shlobj.h>
#include <shlguid.h>
#include <comdef.h>
#include <atlconv.h>	// for ATL string conversion macros
#include "resource.h"   // main symbols
#include "../Common/EazyCompareContextMenu.h"

/**
 * @brief Class for handling shell extension tasks
 */
class ATL_NO_VTABLE CEazyCompareShell :
		public CComObjectRootEx<CComSingleThreadModel>,
		public CComCoClass<CEazyCompareShell, &CLSID_EazyCompareShell>,
		public IDispatchImpl<IEazyCompareShell, &IID_IEazyCompareShell, &LIBID_SHELLEXTENSIONLib>,
		public IShellExtInit,
		public IContextMenu
{
public:
	CEazyCompareShell();
	~CEazyCompareShell();

	DECLARE_REGISTRY_RESOURCEID(IDR_EAZYCOMPARESHELL)

	DECLARE_PROTECT_FINAL_CONSTRUCT()

	BEGIN_COM_MAP(CEazyCompareShell)
	COM_INTERFACE_ENTRY(IEazyCompareShell)
	COM_INTERFACE_ENTRY(IDispatch)
	COM_INTERFACE_ENTRY(IShellExtInit)
	COM_INTERFACE_ENTRY(IContextMenu)
	END_COM_MAP()

// IEazyCompareShell
protected:
	HBITMAP m_MergeBmp, m_MergeDirBmp; /**< Icon */
	inline static HMENU s_hMenuLastAdded = nullptr;
	inline static UINT s_uidCmdLastAdded = 0;
	EazyCompareContextMenu m_contextMenu;

	int DrawMenu(HMENU hmenu, UINT uMenuIndex, UINT uidFirstCmd);

public:
	// IShellExtInit
	STDMETHOD(Initialize)(LPCITEMIDLIST, LPDATAOBJECT, HKEY);

	// IContextMenu
	STDMETHOD(GetCommandString)(UINT_PTR, UINT, UINT*, LPSTR, UINT);
	STDMETHOD(InvokeCommand)(LPCMINVOKECOMMANDINFO);
	STDMETHOD(QueryContextMenu)(HMENU, UINT, UINT, UINT, UINT);
};

