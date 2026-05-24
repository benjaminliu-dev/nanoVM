
#include "iniparser.hpp"

std::vector<std::string> extractLinesWithDelims(const char* text);
std::vector<std::string> split(const std::string& str, char delimiter);

INIEntry::INIEntry(const char* newkey, const char* newvalue)
{
    this->key = _strdup(newkey);
    this->value = _strdup(newvalue);
}

INIEntry::~INIEntry()
{
    free((void*)this->key);
    free((void*)this->value);
}

INISection::INISection(const char* newname)
{
    this->name = _strdup(newname);
}

INISection::~INISection()
{
    free((void*)this->name);
    for (size_t i = 0; i < this->entries.size(); i++)
    {
        delete this->entries[i];
    }
}

INIParser::INIParser(const char* data)
{
    this->data = _strdup(data);
}

std::string INIParser::find(std::string sectionName, std::string key)
{
    INISection section = NULL;

    for (const auto& s : this->sections)
    {
        for (const auto& e : s->entries)
        {
            if (e->key == key)
            {
                return e->value;
            }
        }
    }

    return NULL;
}

bool INIParser::parse()
{
    if (!this->data)
    {
        return false;
    }

    std::vector<std::string> lines = extractLinesWithDelims(this->data);
    std::string currentSection;

    for (const auto& line : lines)
    {
        if (line.empty()) continue;

        // Section header
        if (line.front() == '[' && line.back() == ']')
        {
            std::string sectionName = line.substr(1, line.size() - 2); // exclude [ ]
            INISection* section = new INISection(sectionName.c_str());
            this->sections.push_back(section);
            currentSection = sectionName;
        }
        else
        {
            // Must have a current section
            if (currentSection.empty())
            {
                return false;
            }

            auto values = split(line, '=');
            if (values.size() < 2)
            {
                continue;
            }

            std::string key = values[0];
            std::string value = values[1];
            INIEntry* entry = new INIEntry(key.c_str(), value.c_str());

            for (auto* section : this->sections)
            {
                if (section->name && currentSection == section->name)
                {
                    section->entries.push_back(entry);
                    break;
                }
            }
        }
    }

    return true;
}
std::vector<std::string> split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    size_t start = 0;
    size_t end = str.find(delimiter);

    while (end != std::string::npos) {
        tokens.push_back(str.substr(start, end - start));
        start = end + 1;
        end = str.find(delimiter, start);
    }
    tokens.push_back(str.substr(start)); // last token
    return tokens;
}


std::vector<std::string> extractLinesWithDelims(const char* text)
{
    std::vector<std::string> lines;
    const char* start = text;

    for (const char* p = text; ; ++p)
    {
        if (*p == '\n' || *p == '\0')
        {
            std::string line(start, p - start + 1);
            lines.push_back(line);

            if (*p == '\0') break;
            start = p + 1;
        }
    }

    return lines;
}