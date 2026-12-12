#pragma once

namespace ffx::nav {
inline constexpr unsigned CategoryCount = 8;

struct CategoryRecord {
    unsigned catalogIndex;
    const wchar_t* name;
};

inline constexpr CategoryRecord Categories[CategoryCount] = {
    {0, L"All"},
    {1, L"Exit"},
    {2, L"Event"},
    {3, L"Save Sphere"},
    {4, L"Treasure Chest"},
    {7, L"Shop"},
    {5, L"NPC"},
    {6, L"Object"},
};

inline const wchar_t* categoryName(unsigned browserIndex) {
    return browserIndex < CategoryCount ? Categories[browserIndex].name : L"";
}

inline const wchar_t* catalogCategoryName(unsigned catalogIndex) {
    for (unsigned i = 1; i < CategoryCount; ++i)
        if (Categories[i].catalogIndex == catalogIndex)
            return Categories[i].name;
    return L"";
}
}
