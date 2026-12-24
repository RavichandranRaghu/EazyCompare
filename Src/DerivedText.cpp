/**
 * @file  DerivedText.cpp
 *
 * @brief Text in a normal form, so that only differences in meaning are left.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "pch.h"
#include "DerivedText.h"
#include <algorithm>
#include <map>
#include <vector>

namespace DerivedText
{

namespace
{

bool IsSpace(tchar_t ch) { return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '\f'; }
bool IsDigit(tchar_t ch) { return ch >= '0' && ch <= '9'; }
bool IsHex(tchar_t ch) { return IsDigit(ch) || (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F'); }
bool IsWord(tchar_t ch) { return IsDigit(ch) || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_' || ch == '$' || ch > 127; }

String Trim(const String& text)
{
	size_t begin = 0, end = text.length();
	while (begin < end && IsSpace(text[begin]))
		++begin;
	while (end > begin && IsSpace(text[end - 1]))
		--end;
	return text.substr(begin, end - begin);
}

std::vector<String> SplitLines(const String& text)
{
	std::vector<String> lines;
	for (size_t pos = 0; pos < text.length(); )
	{
		size_t end = text.find_first_of(_T("\r\n"), pos);
		if (end == String::npos)
			end = text.length();
		lines.push_back(text.substr(pos, end - pos));
		pos = end + (text.compare(end, 2, _T("\r\n")) == 0 ? 2 : 1);
	}
	return lines;
}

constexpr int MAX_DEPTH = 500;

class JsonSorter
{
public:
	explicit JsonSorter(const String& text) : m_text(text) {}
	bool Run(String& result)
	{
		if (!Value(result, 0))
			return false;
		Skip();
		result += '\n';
		return m_pos == m_text.length();
	}

private:
	void Skip()
	{
		while (m_pos < m_text.length() && (IsSpace(m_text[m_pos]) || m_text[m_pos] == 0xFEFF))
			++m_pos;
	}
	bool Text(String& result)
	{
		const size_t begin = m_pos++;
		while (m_pos < m_text.length() && m_text[m_pos] != '"')
			m_pos += m_text[m_pos] == '\\' ? 2 : 1;
		if (m_pos >= m_text.length())
			return false;
		result = m_text.substr(begin, ++m_pos - begin);
		return true;
	}
	bool Value(String& result, int depth)
	{
		Skip();
		if (m_pos >= m_text.length() || depth > MAX_DEPTH)
			return false;
		const tchar_t ch = m_text[m_pos];
		if (ch == '"')
			return Text(result);
		if (ch == '{' || ch == '[')
		{
			const bool bObject = ch == '{';
			std::vector<std::pair<String, String>> items;
			++m_pos;
			Skip();
			if (m_pos < m_text.length() && m_text[m_pos] == (bObject ? '}' : ']'))
			{
				++m_pos;
				result = bObject ? _T("{}") : _T("[]");
				return true;
			}
			while (true)
			{
				std::pair<String, String> item;
				Skip();
				if (bObject)
				{
					if (m_pos >= m_text.length() || m_text[m_pos] != '"' || !Text(item.first))
						return false;
					Skip();
					if (m_pos >= m_text.length() || m_text[m_pos++] != ':')
						return false;
				}
				if (!Value(item.second, depth + 1))
					return false;
				items.push_back(std::move(item));
				Skip();
				if (m_pos >= m_text.length())
					return false;
				const tchar_t next = m_text[m_pos++];
				if (next == (bObject ? '}' : ']'))
					break;
				if (next != ',')
					return false;
			}
			if (bObject)
				std::stable_sort(items.begin(), items.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
			result = bObject ? _T("{") : _T("[");
			for (size_t i = 0; i < items.size(); ++i)
			{
				result += _T("\n") + String((depth + 1) * 2, ' ');
				if (bObject)
					result += items[i].first + _T(": ");
				result += items[i].second;
				if (i + 1 < items.size())
					result += ',';
			}
			result += _T("\n") + String(depth * 2, ' ') + (bObject ? _T("}") : _T("]"));
			return true;
		}
		const size_t begin = m_pos;
		while (m_pos < m_text.length() && (IsWord(m_text[m_pos]) || m_text[m_pos] == '-' || m_text[m_pos] == '+' || m_text[m_pos] == '.'))
			++m_pos;
		result = m_text.substr(begin, m_pos - begin);
		return !result.empty() && (result == _T("true") || result == _T("false") || result == _T("null") || IsDigit(result[0]) || result[0] == '-');
	}

	const String& m_text;
	size_t m_pos = 0;
};

class XmlSorter
{
public:
	explicit XmlSorter(const String& text) : m_text(text) {}
	bool Run(String& result)
	{
		std::vector<String> nodes;
		bool bElement = false;
		if (!Content(nodes, _T(""), 0, bElement) || m_pos != m_text.length() || !bElement)
			return false;
		for (const auto& node : nodes)
			result += node;
		return true;
	}

private:
	bool SkipPast(const tchar_t* mark)
	{
		const size_t end = m_text.find(mark, m_pos);
		if (end == String::npos)
			return false;
		m_pos = end + tc::tcslen(mark);
		return true;
	}
	bool Name(String& name)
	{
		const size_t begin = m_pos;
		while (m_pos < m_text.length() && !IsSpace(m_text[m_pos]) && String(_T("/>=<")).find(m_text[m_pos]) == String::npos)
			++m_pos;
		name = m_text.substr(begin, m_pos - begin);
		return !name.empty();
	}
	void Skip()
	{
		while (m_pos < m_text.length() && IsSpace(m_text[m_pos]))
			++m_pos;
	}
	/** @brief Read nodes up to the closing tag of the parent. */
	bool Content(std::vector<String>& nodes, const String& parent, int depth, bool& bElement)
	{
		if (depth > MAX_DEPTH)
			return false;
		const String indent(depth * 2, ' ');
		while (m_pos < m_text.length())
		{
			if (m_text[m_pos] != '<')
			{
				const size_t end = (std::min)(m_text.find('<', m_pos), m_text.length());
				const String text = Trim(m_text.substr(m_pos, end - m_pos));
				m_pos = end;
				if (!text.empty() && text != String(1, static_cast<tchar_t>(0xFEFF)))
				{
					if (parent.empty())
						return false;
					nodes.push_back(indent + text + _T("\n"));
				}
				continue;
			}
			if (m_text.compare(m_pos, 4, _T("<!--")) == 0)
			{
				if (!SkipPast(_T("-->")))
					return false;
				continue;
			}
			if (m_text.compare(m_pos, 9, _T("<![CDATA[")) == 0)
			{
				const size_t begin = m_pos;
				if (!SkipPast(_T("]]>")))
					return false;
				nodes.push_back(indent + m_text.substr(begin, m_pos - begin) + _T("\n"));
				continue;
			}
			if (m_text.compare(m_pos, 2, _T("<?")) == 0)
			{
				if (!SkipPast(_T("?>")))
					return false;
				continue;
			}
			if (m_text.compare(m_pos, 2, _T("<!")) == 0)
			{
				// A document type can have its own rules in brackets
				const size_t mark = m_text.find_first_of(_T("[>"), m_pos);
				if (mark != String::npos && m_text[mark] == '[')
				{
					m_pos = mark;
					if (!SkipPast(_T("]")))
						return false;
				}
				if (!SkipPast(_T(">")))
					return false;
				continue;
			}
			if (m_text.compare(m_pos, 2, _T("</")) == 0)
			{
				String name;
				m_pos += 2;
				if (!Name(name) || name != parent)
					return false;
				Skip();
				if (m_pos >= m_text.length() || m_text[m_pos++] != '>')
					return false;
				std::stable_sort(nodes.begin(), nodes.end());
				return true;
			}
			String name;
			++m_pos;
			if (!Name(name))
				return false;
			std::map<String, String> attributes;
			bool bEmpty = false;
			while (true)
			{
				Skip();
				if (m_pos >= m_text.length())
					return false;
				if (m_text[m_pos] == '>')
				{
					++m_pos;
					break;
				}
				if (m_text.compare(m_pos, 2, _T("/>")) == 0)
				{
					m_pos += 2;
					bEmpty = true;
					break;
				}
				String key;
				if (!Name(key))
					return false;
				Skip();
				if (m_pos >= m_text.length() || m_text[m_pos++] != '=')
					return false;
				Skip();
				const tchar_t quote = m_pos < m_text.length() ? m_text[m_pos] : 0;
				if (quote != '"' && quote != '\'')
					return false;
				const size_t end = m_text.find(quote, m_pos + 1);
				if (end == String::npos)
					return false;
				attributes[key] = m_text.substr(m_pos + 1, end - m_pos - 1);
				m_pos = end + 1;
			}
			std::vector<String> children;
			bool bChild = false;
			if (!bEmpty && !Content(children, name, depth + 1, bChild))
				return false;
			bElement = true;
			String node = indent + _T("<") + name;
			for (const auto& [key, value] : attributes)
				node += _T(" ") + key + _T("=\"") + value + _T("\"");
			if (children.empty())
				node += _T("/>\n");
			else if (children.size() == 1 && !bChild)
				node += _T(">") + Trim(children[0]) + _T("</") + name + _T(">\n");
			else
			{
				node += _T(">\n");
				for (const auto& child : children)
					node += child;
				node += indent + _T("</") + name + _T(">\n");
			}
			nodes.push_back(node);
		}
		return parent.empty();
	}

	const String& m_text;
	size_t m_pos = 0;
};

}

String SortIni(const String& text)
{
	std::map<String, std::vector<std::pair<String, String>>> sections;
	String section;
	const auto lines = SplitLines(text);
	for (size_t i = 0; i < lines.size(); ++i)
	{
		String line = Trim(lines[i]);
		if (line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '!')
			continue;
		if (line.front() == '[' && line.back() == ']')
		{
			section = line;
			sections[section];
			continue;
		}
		// A line can go on after a backslash
		while (line.back() == '\\' && i + 1 < lines.size())
		{
			line.pop_back();
			line += Trim(lines[++i]);
			if (line.empty())
				break;
		}
		const size_t sep = line.find_first_of(_T("=:"));
		const String key = Trim(line.substr(0, sep));
		sections[section].emplace_back(key, sep == String::npos ? key : key + _T("=") + Trim(line.substr(sep + 1)));
	}
	String result;
	for (auto& [name, items] : sections)
	{
		if (!name.empty())
			result += name + _T("\n");
		std::stable_sort(items.begin(), items.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
		for (const auto& item : items)
			result += item.second + _T("\n");
	}
	return result;
}

bool SortJson(const String& text, String& result)
{
	result.clear();
	return JsonSorter(text).Run(result);
}

bool SortXml(const String& text, String& result)
{
	result.clear();
	return XmlSorter(text).Run(result);
}

bool SortKeys(const String& text, const String& ext, String& result)
{
	const String trimmed = Trim(text.substr(0, 4096));
	const size_t first = !trimmed.empty() && trimmed[0] == 0xFEFF ? 1 : 0;
	const tchar_t ch = trimmed.length() > first ? trimmed[first] : 0;
	if (ch == '<')
		return SortXml(text, result);
	if (ch == '{' || (ch == '[' && strutils::compare_nocase(ext, _T(".json")) == 0))
		return SortJson(text, result);
	result = SortIni(text);
	return true;
}

String PlainJava(const String& text)
{
	std::vector<String> imports, tokens;
	const size_t n = text.length();
	for (size_t i = 0; i < n; )
	{
		const tchar_t ch = text[i];
		if (IsSpace(ch) || ch == 0xFEFF)
			++i;
		else if (text.compare(i, 2, _T("//")) == 0)
			i = (std::min)(text.find_first_of(_T("\r\n"), i), n);
		else if (text.compare(i, 2, _T("/*")) == 0)
		{
			const size_t end = text.find(_T("*/"), i + 2);
			i = end == String::npos ? n : end + 2;
		}
		else if (text.compare(i, 3, _T("\"\"\"")) == 0)
		{
			size_t end = text.find(_T("\"\"\""), i + 3);
			end = end == String::npos ? n : end + 3;
			tokens.push_back(text.substr(i, end - i));
			i = end;
		}
		else if (ch == '"' || ch == '\'')
		{
			size_t end = i + 1;
			while (end < n && text[end] != ch && text[end] != '\n')
				end += text[end] == '\\' ? 2 : 1;
			end = (std::min)(end + 1, n);
			tokens.push_back(text.substr(i, end - i));
			i = end;
		}
		else if (IsWord(ch))
		{
			size_t end = i;
			while (end < n && (IsWord(text[end]) || (text[end] == '.' && IsDigit(ch))))
				++end;
			tokens.push_back(text.substr(i, end - i));
			i = end;
		}
		else
		{
			static const tchar_t* const operators[] = { _T(">>>="), _T("<<="), _T(">>="), _T("..."), _T("->"), _T("::"), _T("++"), _T("--"),
				_T("&&"), _T("||"), _T("=="), _T("!="), _T("<="), _T(">="), _T("+="), _T("-="), _T("*="), _T("/="), _T("%="), _T("&="), _T("|="), _T("^=") };
			String token(1, ch);
			for (const tchar_t* op : operators)
			{
				if (text.compare(i, tc::tcslen(op), op) == 0)
				{
					token = op;
					break;
				}
			}
			tokens.push_back(token);
			i += token.length();
		}
	}
	String result, line;
	int depth = 0, parens = 0;
	bool bImportsWritten = false;
	auto flush = [&]() {
		if (line.empty())
			return;
		if (line.compare(0, 7, _T("import ")) == 0)
		{
			imports.push_back(line);
		}
		else
		{
			if (!bImportsWritten && line.compare(0, 8, _T("package ")) != 0)
			{
				std::sort(imports.begin(), imports.end());
				for (const auto& item : imports)
					result += item + _T("\n");
				bImportsWritten = true;
			}
			result += String((std::max)(depth, 0) * 2, ' ') + line + _T("\n");
		}
		line.clear();
	};
	auto isOneOf = [](const String& token, const tchar_t* chars) { return token.length() == 1 && tc::tcschr(chars, token[0]) != nullptr; };
	for (size_t i = 0; i < tokens.size(); ++i)
	{
		const String& token = tokens[i];
		if (token == _T("}") && parens == 0)
		{
			flush();
			--depth;
			line = token;
			// "};" and "})" stay on one line
			if (i + 1 >= tokens.size() || !isOneOf(tokens[i + 1], _T(";),.")))
				flush();
			continue;
		}
		if (!line.empty())
		{
			const String& previous = tokens[i - 1];
			const bool bJoin = isOneOf(token, _T(";,).]")) || isOneOf(previous, _T("(.[@!~")) || token == _T("::") || previous == _T("::") ||
				token == _T("++") || token == _T("--") || ((token == _T("(") || token == _T("[")) && IsWord(previous.back()));
			if (!bJoin)
				line += ' ';
		}
		line += token;
		if (token == _T("("))
			++parens;
		else if (token == _T(")"))
			parens = (std::max)(parens - 1, 0);
		else if (parens == 0 && token == _T("{"))
		{
			flush();
			++depth;
		}
		else if (parens == 0 && token == _T(";"))
			flush();
	}
	flush();
	if (!bImportsWritten)
	{
		std::sort(imports.begin(), imports.end());
		for (const auto& item : imports)
			result += item + _T("\n");
	}
	return result;
}

String PlainLog(const String& text)
{
	String result;
	result.reserve(text.length());
	const size_t n = text.length();
	for (size_t i = 0; i < n; )
	{
		if (!IsHex(text[i]) || (i > 0 && IsWord(text[i - 1]) && !IsDigit(text[i])))
		{
			result += text[i++];
			continue;
		}
		// Long hexadecimal numbers and GUIDs
		size_t end = i;
		int digits = 0;
		while (end < n && (IsHex(text[end]) || (text[end] == '-' && end + 1 < n && IsHex(text[end + 1]))))
			digits += IsDigit(text[end++]) ? 1 : 0;
		const bool bWordEnd = end >= n || !IsWord(text[end]);
		const String part = text.substr(i, end - i);
		const bool bHasLetter = std::any_of(part.begin(), part.end(), [](tchar_t ch) { return !IsDigit(ch) && ch != '-'; });
		if (bWordEnd && bHasLetter && digits > 0 && part.length() >= 8)
		{
			result += _T("<id>");
			i = end;
			continue;
		}
		if (!IsDigit(text[i]))
		{
			result += text[i++];
			continue;
		}
		// Dates and times, for example 2026-12-23T10:15:30,123+05:30
		end = i;
		int groups = 0, colons = 0, dashes = 0;
		while (end < n)
		{
			const size_t begin = end;
			while (end < n && IsDigit(text[end]))
				++end;
			if (end == begin)
				break;
			++groups;
			if (end + 1 < n && tc::tcschr(_T(":-/.,T+ "), text[end]) != nullptr && IsDigit(text[end + 1]))
			{
				const tchar_t sep = text[end];
				if (sep == ' ' && !(dashes >= 2 && colons == 0))
					break;
				colons += sep == ':' ? 1 : 0;
				dashes += sep == '-' || sep == '/' ? 1 : 0;
				++end;
			}
			else
			{
				break;
			}
		}
		if (groups >= 3 && (colons >= 1 || dashes >= 2))
		{
			if (end < n && text[end] == 'Z')
				++end;
			result += _T("<time>");
			i = end;
			continue;
		}
		while (i < n && IsDigit(text[i]))
			++i;
		result += '#';
	}
	return result;
}

String HideSecrets(const String& text)
{
	static const tchar_t* const names[] = { _T("password"), _T("passwd"), _T("pwd"), _T("secret"), _T("token"), _T("apikey"), _T("api_key"),
		_T("api-key"), _T("accesskey"), _T("access_key"), _T("access-key"), _T("privatekey"), _T("private_key"), _T("credential"), _T("authorization") };
	String result;
	for (size_t pos = 0; pos < text.length(); )
	{
		size_t end = text.find('\n', pos);
		end = end == String::npos ? text.length() : end + 1;
		String line = text.substr(pos, end - pos);
		pos = end;
		String lower = strutils::makelower(line);
		for (const tchar_t* name : names)
		{
			for (size_t at = lower.find(name); at != String::npos; at = lower.find(name, at + 1))
			{
				// name, optional rest of the word and quote, separator, value
				size_t i = at + tc::tcslen(name);
				while (i < line.length() && (IsWord(line[i]) || line[i] == '-' || line[i] == '.'))
					++i;
				while (i < line.length() && (line[i] == '"' || line[i] == '\'' || line[i] == ' ' || line[i] == '\t'))
					++i;
				if (i >= line.length() || (line[i] != '=' && line[i] != ':' && line[i] != '>'))
					continue;
				++i;
				while (i < line.length() && (line[i] == ' ' || line[i] == '\t'))
					++i;
				const tchar_t quote = i < line.length() && (line[i] == '"' || line[i] == '\'') ? line[i++] : 0;
				size_t last = i;
				while (last < line.length() && line[last] != '\r' && line[last] != '\n' &&
					(quote ? line[last] != quote : line[last] != '<' && line[last] != '&' && line[last] != ',' && line[last] != ';'))
				{
					// A quote after a backslash belongs to the secret
					if (quote && line[last] == '\\' && last + 1 < line.length() && (line[last + 1] == quote || line[last + 1] == '\\'))
						++last;
					++last;
				}
				if (last == i)
					continue;
				// Always the same length, because the length is a hint too
				line.replace(i, last - i, _T("******"));
				lower.replace(i, last - i, _T("******"));
			}
		}
		result += line;
	}
	return result;
}

}
