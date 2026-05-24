

#include <vector>
#include <string>
#include <iostream>



class INIEntry {
public:
	INIEntry(const char* newkey, const char* newvalue);
	~INIEntry();
	const char* key;
	const char* value;
};

class INISection {
public:
	INISection(const char* newname);
	~INISection();
	std::vector<INIEntry*> entries;
	const char* name;
};

class INIParser {
public:
	INIParser(const char* data);
	~INIParser();
	bool parse();
	std::string find(std::string sectionName, std::string key);
	std::vector<INISection*> sections;
	const char* data;
};