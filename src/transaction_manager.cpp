#include "transaction_manager.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>

static bool atomicWrite(const std::string& path, const std::string& data) {
    std::string tmp = path + ".tmp";
    std::ofstream f(tmp); if (!f) return false;
    f << data; f.close();
    return std::rename(tmp.c_str(), path.c_str()) == 0;
}
static std::string trimT(const std::string& s) {
    auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}

TransactionManager::TransactionManager(const std::string& p) : path_(p) { load(); }

void TransactionManager::updateMaxId() {
    maxId_ = 0; for (const auto& t : txns_) if (t.id>maxId_) maxId_ = t.id;
}
int TransactionManager::nextId() const { return maxId_+1; }

void TransactionManager::load() {
    txns_.clear();
    std::ifstream f(path_); if (!f) return;
    std::string line; int ln=0;
    while (std::getline(f,line)) {
        ++ln; line=trimT(line); if (line.empty()) continue;
        Transaction t; std::string err;
        if (!Transaction::fromCSV(line,t,err))
            std::cerr << "[warning] transactions.txt line " << ln << ": " << err << "\n";
        else txns_.push_back(t);
    }
    updateMaxId();
}
void TransactionManager::save() const {
    std::string out;
    for (const auto& t : txns_) out += t.toCSV() + '\n';
    atomicWrite(path_, out);
}
void TransactionManager::addTransaction(Transaction t) {
    if (t.id<=0) t.id=nextId();
    if (t.id>maxId_) maxId_=t.id;
    txns_.push_back(std::move(t)); save();
}
bool TransactionManager::removeTransaction(int id) {
    auto it=std::find_if(txns_.begin(),txns_.end(),[id](const Transaction& t){return t.id==id;});
    if (it==txns_.end()) return false;
    txns_.erase(it); updateMaxId(); save(); return true;
}
std::optional<Transaction> TransactionManager::getLastTransaction() const {
    if (txns_.empty()) return std::nullopt;
    return *std::max_element(txns_.begin(),txns_.end(),
        [](const Transaction& a,const Transaction& b){return a.id<b.id;});
}
std::vector<Transaction> TransactionManager::listTransactions(const TransactionFilter& f) const {
    std::string kw=f.keyword;
    std::transform(kw.begin(),kw.end(),kw.begin(),::tolower);
    std::vector<Transaction> out;
    for (const auto& t : txns_) {
        if (!f.yearMonth.empty() && t.date.toYearMonth()!=f.yearMonth) continue;
        if (!f.category.empty()  && t.category!=f.category) continue;
        if (!kw.empty()) {
            auto lc=[](std::string s){std::transform(s.begin(),s.end(),s.begin(),::tolower);return s;};
            if (lc(t.note).find(kw)==std::string::npos && lc(t.category).find(kw)==std::string::npos) continue;
        }
        out.push_back(t);
    }
    std::sort(out.begin(),out.end(),[](const Transaction& a,const Transaction& b){
        return a.date==b.date ? b.id<a.id : b.date<a.date;});
    return out;
}
void TransactionManager::renameCategory(const std::string& from, const std::string& to) {
    bool changed=false;
    for (auto& t : txns_) if (t.category==from) { t.category=to; changed=true; }
    if (changed) save();
}
