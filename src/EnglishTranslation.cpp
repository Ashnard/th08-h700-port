#include "EnglishTranslation.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>

namespace
{
struct TranslationTables
{
    TranslationTables() : loaded(false), active(false) {}

    bool loaded;
    bool active;
    std::map<std::string, std::string> ui;
    std::map<int, std::string> spells;
    std::map<int, std::string> owners;
    std::map<int, std::string> comments1;
    std::map<int, std::string> comments2;
};

void StripLineEnd(char *line)
{
    size_t length = strlen(line);
    while (length > 0 && (line[length - 1] == '\n' || line[length - 1] == '\r'))
    {
        line[--length] = '\0';
    }
}

TranslationTables &GetTables()
{
    static TranslationTables tables;
    if (tables.loaded)
    {
        return tables;
    }
    tables.loaded = true;

    FILE *uiFile = fopen("english/ui.dat", "rb");
    if (uiFile != NULL)
    {
        tables.active = true;
        char line[2048];
        while (fgets(line, sizeof(line), uiFile) != NULL)
        {
            StripLineEnd(line);
            if (line[0] == '\0' || line[0] == '#')
            {
                continue;
            }
            char *equals = strchr(line, '=');
            if (equals == NULL)
            {
                continue;
            }
            *equals = '\0';
            tables.ui[line] = equals + 1;
        }
        fclose(uiFile);
    }

    FILE *spellFile = fopen("english/spells.dat", "rb");
    if (spellFile != NULL)
    {
        tables.active = true;
        char line[1024];
        while (fgets(line, sizeof(line), spellFile) != NULL)
        {
            StripLineEnd(line);
            char *tab = strchr(line, '\t');
            if (tab == NULL)
            {
                continue;
            }
            *tab = '\0';
            char *end = NULL;
            long id = strtol(line, &end, 10);
            if (end != line)
            {
                tables.spells[(int)id] = tab + 1;
            }
        }
        fclose(spellFile);
    }

    FILE *commentFile = fopen("english/spellcomments.dat", "rb");
    if (commentFile != NULL)
    {
        tables.active = true;
        char line[4096];
        while (fgets(line, sizeof(line), commentFile) != NULL)
        {
            StripLineEnd(line);
            char *firstTab = strchr(line, '\t');
            if (firstTab == NULL)
            {
                continue;
            }
            *firstTab = '\0';
            char *end = NULL;
            long id = strtol(line, &end, 10);
            if (end == line)
            {
                continue;
            }
            char *owner = firstTab + 1;
            char *secondTab = strchr(owner, '\t');
            char *comment1 = (char *)"";
            char *comment2 = (char *)"";
            if (secondTab != NULL)
            {
                *secondTab = '\0';
                comment1 = secondTab + 1;
                char *thirdTab = strchr(comment1, '\t');
                if (thirdTab != NULL)
                {
                    *thirdTab = '\0';
                    comment2 = thirdTab + 1;
                }
            }
            int key = (int)id;
            tables.owners[key] = owner;
            tables.comments1[key] = comment1;
            tables.comments2[key] = comment2;
        }
        fclose(commentFile);
    }

    return tables;
}
} // namespace

namespace EnglishTranslation
{
const char *Text(const char *key, const char *fallback)
{
    if (key != NULL)
    {
        TranslationTables &tables = GetTables();
        std::map<std::string, std::string>::const_iterator it = tables.ui.find(key);
        if (it != tables.ui.end())
        {
            return it->second.c_str();
        }
    }
    return fallback;
}

const char *Indexed(const char *prefix, int index, const char *fallback)
{
    if (prefix != NULL)
    {
        char number[32];
        snprintf(number, sizeof(number), "%d", index);
        std::string key = std::string(prefix) + number;
        TranslationTables &tables = GetTables();
        std::map<std::string, std::string>::const_iterator it = tables.ui.find(key);
        if (it != tables.ui.end())
        {
            return it->second.c_str();
        }
    }
    return fallback;
}

const char *Character(int id, const char *fallback)
{
    return Indexed("char.", id, fallback);
}

const char *SpellName(int id, const char *fallback)
{
    TranslationTables &tables = GetTables();
    std::map<int, std::string>::const_iterator it = tables.spells.find(id);
    if (it != tables.spells.end())
    {
        return it->second.c_str();
    }
    return fallback;
}

const char *SpellOwner(int id, const char *fallback)
{
    TranslationTables &tables = GetTables();
    std::map<int, std::string>::const_iterator it = tables.owners.find(id);
    if (it != tables.owners.end())
    {
        return it->second.c_str();
    }
    return fallback;
}

const char *SpellCommentLine(int id, int line, const char *fallback)
{
    TranslationTables &tables = GetTables();
    std::map<int, std::string> &comments = (line == 0) ? tables.comments1 : tables.comments2;
    std::map<int, std::string>::const_iterator it = comments.find(id);
    if (it != comments.end())
    {
        return it->second.c_str();
    }
    return fallback;
}

bool IsActive()
{
    return GetTables().active;
}
} // namespace EnglishTranslation
