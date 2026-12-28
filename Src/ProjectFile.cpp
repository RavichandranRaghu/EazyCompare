/* Modified for Eazy Compare on 2026-12-28. Based on WinMerge (https://winmerge.org/). */ // SPDX-License-Identifier: GPL-2.0-or-later
/** 
 * @file  ProjectFile.cpp
 *
 * @brief Implementation file for ProjectFile class.
 */

#include "pch.h"
#include "ProjectFile.h"
#include "SafeXMLReader.h"
#include <stack>
#include <string>
#include <Poco/File.h>
#include <Poco/FileStream.h>
#include <Poco/XML/XMLWriter.h>
#include <Poco/SAX/ContentHandler.h>
#include <Poco/Exception.h>
#include "UnicodeString.h"
#include "unicoder.h"

using Poco::FileStream;
using Poco::XML::ContentHandler;
using Poco::XML::Locator;
using Poco::XML::XMLWriter;
using Poco::XML::XMLChar;
using Poco::XML::XMLString;
using Poco::XML::Attributes;
using Poco::Exception;
using ucr::toTString;
using ucr::toUTF8;

// Constants for xml element names
const char Root_element_name[] = "project";
const char Paths_element_name[] = "paths";
const char Left_element_name[] = "left";
const char Middle_element_name[] = "middle";
const char Right_element_name[] = "right";
const char Left_desc_element_name[] = "left-desc";
const char Middle_desc_element_name[] = "middle-desc";
const char Right_desc_element_name[] = "right-desc";
const char Filter_element_name[] = "filter";
const char Subfolders_element_name[] = "subfolders";
const char Left_ro_element_name[] = "left-readonly";
const char Middle_ro_element_name[] = "middle-readonly";
const char Right_ro_element_name[] = "right-readonly";
const char Unpacker_element_name[] = "unpacker";
const char Prediffer_element_name[] = "prediffer";
const char Window_type_element_name[] = "window-type";
const char Table_delimiter_element_name[] = "table-delimiter";
const char Table_quote_element_name[] = "table-quote";
const char Table_allownewlinesinquotes_element_name[] = "table-allownewlinesinquotes";
const char White_spaces_element_name[] = "white-spaces";
const char Ignore_blank_lines_element_name[] = "ignore-blank-lines";
const char Ignore_case_element_name[] = "ignore-case";
const char Ignore_cr_diff_element_name[] = "ignore-carriage-return-diff";
const char Ignore_numbers_element_name[] = "ignore-numbers";
const char Ignore_codepage_diff_element_name[] = "ignore-codepage-diff";
const char Ignore_comment_diff_element_name[] = "ignore-comment-diff";
const char Ignore_missing_trailing_eol_element_name[] = "ignore-missing-trailing-eol";
const char Ignore_line_breaks_element_name[] = "ignore-line-breaks";
const char Compare_method_element_name[] = "compare-method";
const char Hidden_list_element_name[] = "hidden-list";
const char Hidden_items_element_name[] = "hidden-item";
const char Position_element_name[] = "eazy-position";
const char Unsaved_element_name[] = "eazy-unsaved";
const char Active_element_name[] = "eazy-active";

namespace
{

String xmlch2tstr(const XMLChar *ch, int length)
{
	return toTString(std::string(ch, length));
}

void writeElement(XMLWriter& writer, const std::string& tagname, const std::string& characters)
{
	writer.startElement("", "", tagname);
	writer.characters(characters);
	writer.endElement("", "", tagname);
}

void saveHiddenItems(XMLWriter& writer, const std::vector<String>& hiddenItems) 
{
	writer.startElement("", "", Hidden_list_element_name);
	for (const auto& hiddenItem : hiddenItems) {
		writeElement(writer, Hidden_items_element_name, toUTF8(hiddenItem));
	}
	writer.endElement("", "", Hidden_list_element_name);
}

}

class ProjectFileHandler: public ContentHandler
{
public:
	explicit ProjectFileHandler(std::list<ProjectFileItem> *pProject) : m_pProject(pProject) {}

	void setDocumentLocator(const Locator* loc) {}
	void startDocument() {}
	void endDocument() {}
	void startElement(const XMLString& uri, const XMLString& localName, const XMLString& qname, const Attributes& attributes)
	{
		if (localName == Paths_element_name)
			m_pProject->push_back(ProjectFileItem{});
		m_stack.push(localName);
	}
	void endElement(const XMLString& uri, const XMLString& localName, const XMLString& qname)
	{
		m_stack.pop();
	}
	void characters(const XMLChar ch[], int start, int length)
	{
		//process the entries of third level deep only
		if (m_stack.empty() || m_pProject->size() == 0)
			return;

		ProjectFileItem& currentItem = m_pProject->back();

		const std::string& nodename = m_stack.top();
		const std::string& token = std::string(ch + start, length);

		if (nodename == Left_element_name)
		{
			currentItem.m_paths.SetLeft(currentItem.m_paths.GetLeft() + xmlch2tstr(ch + start, length), false);
			currentItem.m_bHasLeft = true;
		}
		else if (nodename == Middle_element_name)
		{
			currentItem.m_paths.SetMiddle(currentItem.m_paths.GetMiddle() + xmlch2tstr(ch + start, length), false);
			currentItem.m_bHasMiddle = true;
		}
		else if (nodename == Right_element_name)
		{
			currentItem.m_paths.SetRight(currentItem.m_paths.GetRight() + xmlch2tstr(ch + start, length), false);
			currentItem.m_bHasRight = true;
		}
		else if (nodename == Left_desc_element_name)
		{
			currentItem.m_leftDesc = currentItem.GetLeftDesc() + xmlch2tstr(ch + start, length);
			if (!currentItem.m_bHasLeft)
			{
				currentItem.m_bHasLeft = true;
				currentItem.m_paths.SetLeft(_T(""), false);
			}
		}
		else if (nodename == Middle_desc_element_name)
		{
			currentItem.m_middleDesc = currentItem.GetMiddleDesc() + xmlch2tstr(ch + start, length);
			if (!currentItem.m_bHasMiddle)
			{
				currentItem.m_bHasMiddle = true;
				currentItem.m_paths.SetMiddle(_T(""), false);
			}
		}
		else if (nodename == Right_desc_element_name)
		{
			currentItem.m_rightDesc = currentItem.GetRightDesc() + xmlch2tstr(ch + start, length);
			if (!currentItem.m_bHasRight)
			{
				currentItem.m_bHasRight = true;
				currentItem.m_paths.SetRight(_T(""), false);
			}
		}
		else if (nodename == Filter_element_name)
		{
			currentItem.m_filter = currentItem.GetFilter() + xmlch2tstr(ch + start, length);
		}
		else if (nodename == Subfolders_element_name)
		{
			currentItem.m_subfolders = atoi(token.c_str());
		}
		else if (nodename == Left_ro_element_name)
		{
			currentItem.m_bLeftReadOnly = atoi(token.c_str()) != 0;
		}
		else if (nodename == Middle_ro_element_name)
		{
			currentItem.m_bMiddleReadOnly = atoi(token.c_str()) != 0;
		}
		else if (nodename == Right_ro_element_name)
		{
			currentItem.m_bRightReadOnly = atoi(token.c_str()) != 0;
		}
		else if (nodename == Unpacker_element_name)
		{
			currentItem.m_unpacker = currentItem.GetUnpacker() + xmlch2tstr(ch + start, length);
		}
		else if (nodename == Prediffer_element_name)
		{
			currentItem.m_prediffer = currentItem.GetPrediffer() + xmlch2tstr(ch + start, length);
		}
		else if (nodename == Window_type_element_name)
		{
			currentItem.m_nWindowType = atoi(token.c_str());
		}
		else if (nodename == Table_delimiter_element_name)
		{
			currentItem.m_cTableDelimiter = token.c_str()[0];
		}
		else if (nodename == Table_quote_element_name)
		{
			currentItem.m_cTableQuote = token.c_str()[0];
		}
		else if (nodename == Table_allownewlinesinquotes_element_name)
		{
			currentItem.m_bTableAllowNewLinesInQuotes = atoi(token.c_str());
		}
		else if (nodename == White_spaces_element_name)
		{
			currentItem.m_nIgnoreWhite = atoi(token.c_str());
		}
		else if (nodename == Ignore_blank_lines_element_name)
		{
			currentItem.m_bIgnoreBlankLines = atoi(token.c_str()) != 0;
		}
		else if (nodename == Ignore_case_element_name)
		{
			currentItem.m_bIgnoreCase = atoi(token.c_str()) != 0;
		}
		else if (nodename == Ignore_cr_diff_element_name)
		{
			currentItem.m_bIgnoreEol = atoi(token.c_str()) != 0;
		}
		else if (nodename == Ignore_numbers_element_name)
		{
			currentItem.m_bIgnoreNumbers = atoi(token.c_str()) != 0;
		}
		else if (nodename == Ignore_codepage_diff_element_name)
		{
			currentItem.m_bIgnoreCodepage = atoi(token.c_str()) != 0;
		}
		else if (nodename == Ignore_missing_trailing_eol_element_name)
		{
			currentItem.m_bIgnoreMissingTrailingEol = atoi(token.c_str()) != 0;
		}
		else if (nodename == Ignore_line_breaks_element_name)
		{
			currentItem.m_bIgnoreLineBreaks = atoi(token.c_str()) != 0;
		}
		else if (nodename == Ignore_comment_diff_element_name)
		{
			currentItem.m_bFilterCommentsLines = atoi(token.c_str()) != 0;
		}
		else if (nodename == Compare_method_element_name)
		{
			currentItem.m_nCompareMethod = atoi(token.c_str());
		}
		//This nodes are under Hidden_list_element_name
		else if (nodename ==  Hidden_items_element_name)
		{
			currentItem.m_vSavedHiddenItems.push_back(toTString(token));
		}
		else if (nodename == Position_element_name)
		{
			// The text can come in parts
			currentItem.m_position += token;
		}
		else if (nodename == Unsaved_element_name)
		{
			currentItem.m_unsaved += token;
		}
		else if (nodename == Active_element_name)
		{
			currentItem.m_bActive = atoi(token.c_str()) != 0;
		}
	}
	void ignorableWhitespace(const XMLChar ch[], int start, int length)	{}
	void processingInstruction(const XMLString& target, const XMLString& data) {}
	void startPrefixMapping(const XMLString& prefix, const XMLString& uri) {}
	void endPrefixMapping(const XMLString& prefix) {}
	void skippedEntity(const XMLString& name) {}

private:
	std::list<ProjectFileItem> *m_pProject = nullptr;
	std::stack<std::string> m_stack;
};

/** @brief File extension for path files */
const String ProjectFile::PROJECTFILE_EXT = toTString("eazy");

/** @brief Is this the extension of a project file, with or without the dot? Files of WinMerge can be opened too. */
bool ProjectFile::IsProjectExtension(const String& ext)
{
	const String name = !ext.empty() && ext[0] == '.' ? ext.substr(1) : ext;
	return strutils::compare_nocase(name, PROJECTFILE_EXT) == 0 || strutils::compare_nocase(name, _T("WinMerge")) == 0;
}

/** 
 * @brief Standard constructor.
 */
 ProjectFileItem::ProjectFileItem()
: m_bHasLeft(false)
, m_bHasMiddle(false)
, m_bHasRight(false)
, m_bLeftReadOnly(false)
, m_bMiddleReadOnly(false)
, m_bRightReadOnly(false)
, m_bSaveFilter(true)
, m_bSaveSubfolders(true)
, m_bSaveUnpacker(true)
, m_bSavePrediffer(true)
, m_bSaveIgnoreWhite(true)
, m_bSaveIgnoreBlankLines(true)
, m_bSaveIgnoreCase(true)
, m_bSaveIgnoreEol(true)
, m_bSaveIgnoreNumbers(true)
, m_bSaveIgnoreCodepage(true)
, m_bSaveIgnoreMissingTrailingEol(true)
, m_bSaveFilterCommentsLines(true)
, m_bSaveCompareMethod(true)
, m_bSaveHiddenItems(true)
{
}

/** 
 * @brief Returns left path.
 * @param [out] pReadOnly true if readonly was specified for path.
 * @return Left path.
 */
String ProjectFileItem::GetLeft(bool * pReadOnly /*= nullptr*/) const
{
	if (pReadOnly != nullptr)
		*pReadOnly = m_bLeftReadOnly;
	return m_paths.GetLeft();
}

std::optional<ViewPosition> ProjectFileItem::GetPosition() const
{
	ViewPosition p;
	if (sscanf_s(m_position.c_str(), "%d,%d,%d,%d,%d", &p.pane, &p.line, &p.character, &p.topLine, &p.topFiller) != 5)
		return std::nullopt;
	return p;
}

void ProjectFileItem::SetPosition(const ViewPosition& p)
{
	m_position = std::to_string(p.pane) + "," + std::to_string(p.line) + "," + std::to_string(p.character) + "," +
		std::to_string(p.topLine) + "," + std::to_string(p.topFiller);
}

/** @brief Number of sides, then the texts: "2;0,1,3,65001,0,123,456,name.txt" */
UnsavedTexts ProjectFileItem::GetUnsaved() const
{
	UnsavedTexts unsaved;
	const int paneCount = atoi(m_unsaved.c_str());
	if (paneCount < 2 || paneCount > 3)
		return unsaved;
	for (size_t pos = m_unsaved.find(';'); pos != std::string::npos; pos = m_unsaved.find(';', pos + 1))
	{
		UnsavedText text;
		int bModified = 0, bBom = 0, nLength = 0;
		if (sscanf_s(m_unsaved.c_str() + pos + 1, "%d,%d,%d,%d,%d,%lld,%lld,%n", &text.pane, &bModified, &text.unicoding, &text.codepage, &bBom,
				&text.time, &text.size, &nLength) != 7 || nLength == 0)
			continue;
		text.bModified = bModified != 0;
		text.bBom = bBom != 0;
		const size_t start = pos + 1 + nLength;
		text.copy = m_unsaved.substr(start, m_unsaved.find(';', start) - start);
		// Only a name, never a path to another folder
		if (text.pane >= 0 && text.pane < paneCount && !text.copy.empty() && text.copy.find_first_of("\\/:") == std::string::npos)
			unsaved.texts.push_back(text);
	}
	if (!unsaved.texts.empty())
		unsaved.paneCount = paneCount;
	return unsaved;
}

void ProjectFileItem::SetUnsaved(const UnsavedTexts& unsaved)
{
	m_unsaved = std::to_string(unsaved.paneCount);
	for (const auto& text : unsaved.texts)
		m_unsaved += ";" + std::to_string(text.pane) + "," + (text.bModified ? "1" : "0") + "," + std::to_string(text.unicoding) + "," +
			std::to_string(text.codepage) + "," + (text.bBom ? "1" : "0") + "," + std::to_string(text.time) + "," + std::to_string(text.size) + "," + text.copy;
}

/** 
 * @brief Set left path, returns old left path.
 * @param [in] sLeft Left path.
 * @param [in] bReadOnly Will path be recorded read-only?
 */
void ProjectFileItem::SetLeft(const String& sLeft, const bool * pReadOnly /*= nullptr*/)
{
	m_paths.SetLeft(sLeft, false);
	if (pReadOnly != nullptr)
		m_bLeftReadOnly = *pReadOnly;
}

/** 
 * @brief Returns middle path.
 * @param [out] pReadOnly true if readonly was specified for path.
 */
String ProjectFileItem::GetMiddle(bool * pReadOnly /*= nullptr*/) const
{
	if (pReadOnly != nullptr)
		*pReadOnly = m_bMiddleReadOnly;
	return m_paths.GetMiddle();
}

/** 
 * @brief Set middle path, returns old middle path.
 * @param [in] sMiddle Middle path.
 * @param [in] bReadOnly Will path be recorded read-only?
 */
void ProjectFileItem::SetMiddle(const String& sMiddle, const bool * pReadOnly /*= nullptr*/)
{
	m_paths.SetMiddle(sMiddle, false);
	if (pReadOnly != nullptr)
		m_bMiddleReadOnly = *pReadOnly;

	return;
}

/** 
 * @brief Returns right path.
 * @param [out] pReadOnly true if readonly was specified for path.
 * @return Right path.
 */
String ProjectFileItem::GetRight(bool * pReadOnly /*= nullptr*/) const
{
	if (pReadOnly != nullptr)
		*pReadOnly = m_bRightReadOnly;
	return m_paths.GetRight();
}

/** 
 * @brief Set right path, returns old right path.
 * @param [in] sRight Right path.
 * @param [in] bReadOnly Will path be recorded read-only?
 */
void ProjectFileItem::SetRight(const String& sRight, const bool * pReadOnly /*= nullptr*/)
{
	m_paths.SetRight(sRight, false);
	if (pReadOnly != nullptr)
		m_bRightReadOnly = *pReadOnly;
}

/** 
 * @brief Returns left and right paths and recursive from project file
 * 
 * @param [out] files Files in project
 * @param [out] bSubFolders If true subfolders included (recursive compare)
 */
void ProjectFileItem::GetPaths(PathContext& files, bool & bSubfolders) const
{
	files = m_paths;
	if (HasSubfolders())
		bSubfolders = (GetSubfolders() == 1);
}

/** 
 * @brief Open given path-file and read data from it to member variables.
 * @param [in] path Path to project file.
 * @param [out] sError Error string if error happened.
 * @return true if reading succeeded, false if error happened.
 */
bool ProjectFile::Read(const String& path)
{
	ProjectFileHandler handler(&m_items);
	SafeXML::ParseFile(toUTF8(path), handler);
	return true;
}

/** 
 * @brief Save data from member variables to path-file.
 * @param [in] path Path to project file.
 * @param [out] sError Error string if error happened.
 * @return true if saving succeeded, false if error happened.
 */
bool ProjectFile::Save(const String& path) const
{
	// The old file stays until the new one is complete
	const std::string newPath = toUTF8(path) + ".new";
	FileStream out(newPath, FileStream::out | FileStream::trunc);
	XMLWriter writer(out, XMLWriter::WRITE_XML_DECLARATION | XMLWriter::PRETTY_PRINT);
	writer.startDocument();
	writer.startElement("", "", Root_element_name);
	{
		for (auto& item : m_items)
		{
			writer.startElement("", "", Paths_element_name);
			{
				if (!item.m_paths.GetLeft().empty())
					writeElement(writer, Left_element_name, toUTF8(item.m_paths.GetLeft()));
				if (!item.m_paths.GetMiddle().empty())
					writeElement(writer, Middle_element_name, toUTF8(item.m_paths.GetMiddle()));
				if (!item.m_paths.GetRight().empty())
					writeElement(writer, Right_element_name, toUTF8(item.m_paths.GetRight()));
				if (!item.GetLeftDesc().empty())
					writeElement(writer, Left_desc_element_name, toUTF8(item.GetLeftDesc()));
				if (!item.GetMiddleDesc().empty())
					writeElement(writer, Middle_desc_element_name, toUTF8(item.GetMiddleDesc()));
				if (!item.GetRightDesc().empty())
					writeElement(writer, Right_desc_element_name, toUTF8(item.GetRightDesc()));
				if (item.m_bSaveFilter && !item.GetFilter().empty())
					writeElement(writer, Filter_element_name, toUTF8(item.GetFilter()));
				if (item.m_bSaveSubfolders)
					writeElement(writer, Subfolders_element_name, item.GetSubfolders() != 0 ? "1" : "0");
				writeElement(writer, Left_ro_element_name, item.GetLeftReadOnly() ? "1" : "0");
				if (!item.m_paths.GetMiddle().empty())
					writeElement(writer, Middle_ro_element_name, item.GetMiddleReadOnly() ? "1" : "0");
				writeElement(writer, Right_ro_element_name, item.GetRightReadOnly() ? "1" : "0");
				if (item.m_bSaveUnpacker && !item.GetUnpacker().empty())
					writeElement(writer, Unpacker_element_name, toUTF8(item.GetUnpacker()));
				if (item.m_bSavePrediffer && !item.GetPrediffer().empty())
					writeElement(writer, Prediffer_element_name, toUTF8(item.GetPrediffer()));
				if (item.GetWindowType() != -1)
					writeElement(writer, Window_type_element_name, std::to_string(item.GetWindowType()));
				if (item.GetWindowType() == 2 /* table */)
				{
					const tchar_t delim = item.GetTableDelimiter();
					const tchar_t quote = item.GetTableQuote();
					writeElement(writer, Table_delimiter_element_name, toUTF8(String(&delim, 1)));
					writeElement(writer, Table_quote_element_name, toUTF8(String(&quote, 1)));
					writeElement(writer, Table_allownewlinesinquotes_element_name, item.GetTableAllowNewLinesInQuotes() ? "1" : "0");
				}
				if (item.m_bSaveIgnoreWhite)
					writeElement(writer, White_spaces_element_name, std::to_string(item.GetIgnoreWhite()));
				if (item.m_bSaveIgnoreBlankLines)
					writeElement(writer, Ignore_blank_lines_element_name, item.GetIgnoreBlankLines() ? "1" : "0");
				if (item.m_bSaveIgnoreCase)
					writeElement(writer, Ignore_case_element_name, item.GetIgnoreCase() ? "1" : "0");
				if (item.m_bSaveIgnoreEol)
					writeElement(writer, Ignore_cr_diff_element_name, item.GetIgnoreEol() ? "1" : "0");
				if (item.m_bSaveIgnoreNumbers)
					writeElement(writer, Ignore_numbers_element_name, item.GetIgnoreNumbers() ? "1" : "0");
				if (item.m_bSaveIgnoreCodepage)
					writeElement(writer, Ignore_codepage_diff_element_name, item.GetIgnoreCodepage() ? "1" : "0");
				if (item.m_bSaveIgnoreMissingTrailingEol)
					writeElement(writer, Ignore_missing_trailing_eol_element_name, item.GetIgnoreMissingTrailingEol() ? "1" : "0");
				if (item.m_bSaveIgnoreBreakLines)
					writeElement(writer, Ignore_line_breaks_element_name, item.GetIgnoreLineBreaks() ? "1" : "0");
				if (item.m_bSaveFilterCommentsLines)
					writeElement(writer, Ignore_comment_diff_element_name, item.GetFilterCommentsLines()  ? "1" : "0");
				if (item.m_bSaveCompareMethod)
					writeElement(writer, Compare_method_element_name, std::to_string(item.GetCompareMethod()));
				if (item.m_bSaveHiddenItems && item.m_vSavedHiddenItems.size() > 0) 
					saveHiddenItems(writer, item.m_vSavedHiddenItems);
				if (!item.m_position.empty())
					writeElement(writer, Position_element_name, item.m_position);
				if (!item.m_unsaved.empty())
					writeElement(writer, Unsaved_element_name, item.m_unsaved);
				if (item.m_bActive)
					writeElement(writer, Active_element_name, "1");
			}
			writer.endElement("", "", Paths_element_name);
		}
	}
	writer.endElement("", "", Root_element_name);
	writer.endDocument();
	out.close();
	Poco::File newFile(newPath);
	if (!out.good())
	{
		newFile.remove();
		throw Poco::WriteFileException(toUTF8(path));
	}
	try
	{
		newFile.renameTo(toUTF8(path));
	}
	catch (Poco::Exception&)
	{
		newFile.remove();
		throw;
	}
	return true;
}
