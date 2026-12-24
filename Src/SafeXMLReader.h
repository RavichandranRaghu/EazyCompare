// Part of Eazy Compare (https://github.com/RavichandranRaghu/EazyCompare).
// SPDX-License-Identifier: GPL-2.0-or-later
/**
 * @file  SafeXMLReader.h
 *
 * @brief Reads XML files that may come from other people, such as project files.
 */
#pragma once

#include <string>
#include <Poco/SAX/ContentHandler.h>
#include <Poco/SAX/LexicalHandler.h>
#include <Poco/SAX/SAXException.h>
#include <Poco/SAX/SAXParser.h>

namespace SafeXML
{

/**
 * @brief Refuses files with a document type (DOCTYPE).
 * Entities can only be declared there, so such a file can neither read other files nor expand without limit.
 */
class RefuseDocumentType : public Poco::XML::LexicalHandler
{
public:
	void startDTD(const Poco::XML::XMLString&, const Poco::XML::XMLString&, const Poco::XML::XMLString&) override
	{
		throw Poco::XML::SAXException("A document type (DOCTYPE) is not allowed in this file");
	}
	void endDTD() override {}
	void startEntity(const Poco::XML::XMLString&) override {}
	void endEntity(const Poco::XML::XMLString&) override {}
	void startCDATA() override {}
	void endCDATA() override {}
	void comment(const Poco::XML::XMLChar[], int, int) override {}
};

/**
 * @brief Read an XML file without document types or external entities.
 * @param [in] path Path to the file, in UTF-8.
 * @param [in] handler Gets the content.
 * Throws a Poco::Exception if the file cannot be read or is not allowed.
 */
inline void ParseFile(const std::string& path, Poco::XML::ContentHandler& handler)
{
	RefuseDocumentType refuse;
	Poco::XML::SAXParser parser;
	Poco::XML::XMLReader& reader = parser;
	reader.setFeature(Poco::XML::XMLReader::FEATURE_EXTERNAL_GENERAL_ENTITIES, false);
	reader.setFeature(Poco::XML::XMLReader::FEATURE_EXTERNAL_PARAMETER_ENTITIES, false);
	reader.setProperty(Poco::XML::XMLReader::PROPERTY_LEXICAL_HANDLER, static_cast<Poco::XML::LexicalHandler*>(&refuse));
	reader.setContentHandler(&handler);
	reader.parse(path);
}

}
