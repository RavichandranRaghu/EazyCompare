/* Modified for Eazy Compare on 2026-12-23. Based on WinMerge (https://winmerge.org/). */ /* Rewritten for Eazy Compare on 2026-12-23. Based on WinMerge (https://winmerge.org/). */
/**
 * @file ToolbarButtons.cpp
 * @brief Implementation file for toolbar button management.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "ToolbarButtons.h"
#include "EazyIcons.h"
#include "resource.h"

namespace
{

struct ButtonInfo
{
	UINT id;
	int icon;
};

constexpr ButtonInfo g_buttons[] =
{
	{ ID_EAZY_HOME, EazyIcons::Home },
	{ ID_OPTIONS_SHOWDIFFERENT, EazyIcons::Diffs },
	{ ID_OPTIONS_SHOWIDENTICAL, EazyIcons::Same },
	{ ID_OPTIONS_SHOWUNIQUELEFT, EazyIcons::StateLeft },
	{ ID_OPTIONS_SHOWUNIQUERIGHT, EazyIcons::StateRight },
	{ ID_EAZY_SESSIONS, EazyIcons::Sessions },
	{ ID_EAZY_SHOW_ALL, EazyIcons::ShowAll },
	{ ID_EAZY_SHOW_DIFFS, EazyIcons::Diffs },
	{ ID_EAZY_SHOW_SAME, EazyIcons::Same },
	{ ID_EAZY_SHOW_CONTEXT, EazyIcons::Context },
	{ ID_EAZY_SHOW_MINOR, EazyIcons::Minor },
	{ ID_EAZY_RULES, EazyIcons::Rules },
	{ ID_EAZY_FORMAT, EazyIcons::Format },
	{ ID_EAZY_COPY_SIDE, EazyIcons::CopyRight },
	{ ID_L2R, EazyIcons::CopyRight },
	{ ID_R2L, EazyIcons::CopyLeft },
	{ ID_NEXTDIFF, EazyIcons::NextSection },
	{ ID_PREVDIFF, EazyIcons::PrevSection },
	{ ID_SWAPPANES_SWAP12, EazyIcons::Swap },
	{ ID_RESCAN, EazyIcons::Reload },
	{ ID_REFRESH, EazyIcons::Reload },
	{ ID_NEXTCONFLICT, EazyIcons::NextConflict },
	{ ID_PREVCONFLICT, EazyIcons::PrevConflict },
	{ ID_AUTO_MERGE, EazyIcons::AutoMerge },
	{ ID_PREVFILE, EazyIcons::PrevFile },
	{ ID_NEXTFILE, EazyIcons::NextFile },
	{ ID_MERGE_RESULT_CHOOSE_1ST, EazyIcons::Choose1 },
	{ ID_MERGE_RESULT_CHOOSE_2ND, EazyIcons::Choose2 },
	{ ID_MERGE_RESULT_CHOOSE_3RD, EazyIcons::Choose3 },
};

void Append(std::vector<UINT>& buttons, std::initializer_list<UINT> ids)
{
	if (!buttons.empty())
		buttons.push_back(0);
	buttons.insert(buttons.end(), ids);
}

}

namespace ToolbarButtons
{

std::vector<UINT> GetToolbarButtons(FRAMETYPE frameType, int nFiles, bool hasDirDoc, bool hasMergeResultPane)
{
	std::vector<UINT> buttons;
	Append(buttons, { ID_EAZY_HOME, ID_EAZY_SESSIONS });
	switch (frameType)
	{
	case FRAME_FILE:
		Append(buttons, { ID_EAZY_SHOW_ALL, ID_EAZY_SHOW_DIFFS, ID_EAZY_SHOW_SAME });
		Append(buttons, { ID_EAZY_SHOW_CONTEXT, ID_EAZY_SHOW_MINOR });
		Append(buttons, { ID_EAZY_RULES, ID_EAZY_FORMAT });
		if (hasMergeResultPane)
		{
			Append(buttons, { ID_MERGE_RESULT_CHOOSE_1ST, ID_MERGE_RESULT_CHOOSE_2ND });
			if (nFiles > 2)
				buttons.push_back(ID_MERGE_RESULT_CHOOSE_3RD);
		}
		else
		{
			Append(buttons, { ID_EAZY_COPY_SIDE });
		}
		Append(buttons, { ID_NEXTDIFF, ID_PREVDIFF });
		if (nFiles > 2 || hasMergeResultPane)
			Append(buttons, { ID_NEXTCONFLICT, ID_PREVCONFLICT });
		if (nFiles > 2)
			buttons.push_back(ID_AUTO_MERGE);
		Append(buttons, { ID_SWAPPANES_SWAP12, ID_RESCAN });
		break;
	case FRAME_HEXFILE:
	case FRAME_IMGFILE:
		Append(buttons, { ID_EAZY_COPY_SIDE });
		Append(buttons, { ID_NEXTDIFF, ID_PREVDIFF });
		if (nFiles > 2)
			Append(buttons, { ID_NEXTCONFLICT, ID_PREVCONFLICT, ID_AUTO_MERGE });
		Append(buttons, { ID_RESCAN });
		break;
	case FRAME_WEBPAGE:
		Append(buttons, { ID_NEXTDIFF, ID_PREVDIFF });
		Append(buttons, { ID_RESCAN });
		break;
	case FRAME_FOLDER:
		Append(buttons, { ID_OPTIONS_SHOWDIFFERENT, ID_OPTIONS_SHOWIDENTICAL, ID_OPTIONS_SHOWUNIQUELEFT, ID_OPTIONS_SHOWUNIQUERIGHT });
		Append(buttons, { ID_EAZY_RULES });
		Append(buttons, { ID_L2R, ID_R2L });
		Append(buttons, { ID_NEXTDIFF, ID_PREVDIFF });
		Append(buttons, { ID_SWAPPANES_SWAP12, ID_REFRESH });
		break;
	default:
		Append(buttons, { ID_EAZY_RULES });
		break;
	}
	if (hasDirDoc && frameType != FRAME_FOLDER)
		Append(buttons, { ID_PREVFILE, ID_NEXTFILE });
	return buttons;
}

int GetToolbarImageIndex(UINT nID)
{
	for (const auto& button : g_buttons)
	{
		if (button.id == nID)
			return button.icon;
	}
	return 0;
}

int GetToolbarImageCount()
{
	return EazyIcons::Count;
}

String GetToolbarLabel(UINT nID)
{
	switch (nID)
	{
	case ID_OPTIONS_SHOWDIFFERENT: return _("Diffs");
	case ID_OPTIONS_SHOWIDENTICAL: return _("Same");
	case ID_OPTIONS_SHOWUNIQUELEFT: return _("Left Only");
	case ID_OPTIONS_SHOWUNIQUERIGHT: return _("Right Only");
	case ID_EAZY_HOME: return _("Home");
	case ID_EAZY_SESSIONS: return _("Sessions");
	case ID_EAZY_SHOW_ALL: return _("All");
	case ID_EAZY_SHOW_DIFFS: return _("Diffs");
	case ID_EAZY_SHOW_SAME: return _("Same");
	case ID_EAZY_SHOW_CONTEXT: return _("Context");
	case ID_EAZY_SHOW_MINOR: return _("Minor");
	case ID_EAZY_RULES: return _("Rules");
	case ID_EAZY_FORMAT: return _("Format");
	case ID_EAZY_COPY_SIDE: return _("Copy");
	case ID_L2R: return _("Copy Right");
	case ID_R2L: return _("Copy Left");
	case ID_NEXTDIFF: return _("Next Section");
	case ID_PREVDIFF: return _("Prev Section");
	case ID_SWAPPANES_SWAP12: return _("Swap");
	case ID_RESCAN: return _("Reload");
	case ID_REFRESH: return _("Refresh");
	case ID_NEXTCONFLICT: return _("Next Conflict");
	case ID_PREVCONFLICT: return _("Prev Conflict");
	case ID_AUTO_MERGE: return _("Auto Merge");
	case ID_PREVFILE: return _("Prev File");
	case ID_NEXTFILE: return _("Next File");
	case ID_MERGE_RESULT_CHOOSE_1ST: return _("Use Left");
	case ID_MERGE_RESULT_CHOOSE_2ND: return _("Use 2nd");
	case ID_MERGE_RESULT_CHOOSE_3RD: return _("Use 3rd");
	}
	return _T("");
}

}
