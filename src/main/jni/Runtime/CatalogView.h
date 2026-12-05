#pragma once
#include <array>
#include <cctype>
#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace catalog_view {
inline std::string Lower(std::string value) {
    for(auto& ch:value) ch=static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return value;
}
template<class Item> struct Filter {
    using Database=std::vector<Item>;
    struct Row {std::string label,search;int rarity;};
    std::shared_ptr<const Database> database;
    std::vector<Row> rows;
    std::vector<std::size_t> visible;
    std::array<int,5> counts{};
    std::string query;
    int rarity=-1;
    template<class Label,class Rarity>
    void Update(std::shared_ptr<const Database> next,Label label,Rarity classify) {
        if(database==next) return;
        database=std::move(next);rows.clear();visible.clear();counts={};rarity=-1;
        if(!database) return;
        rows.reserve(database->size());counts[0]=static_cast<int>(database->size());
        for(const auto& item:*database) {
            const auto tier=classify(item);
            auto text=label(item);
            auto lower=Lower(text);
            rows.push_back({std::move(text),std::move(lower),tier});
            if(tier>0 && tier<static_cast<int>(counts.size())) ++counts[tier];
        }
    }
    bool Select(const char* text,int tier) {
        auto lower=Lower(text?text:"");
        if(rarity==tier && query==lower) return false;
        rarity=tier;query=std::move(lower);visible.clear();visible.reserve(rows.size());
        for(std::size_t i=0;i<rows.size();++i) {
            const auto& row=rows[i];
            if((!tier || row.rarity==tier) && (query.empty() || row.search.find(query)!=std::string::npos)) visible.push_back(i);
        }
        return true;
    }
};
}
