#pragma once
// Included from direct.cc in its private namespace.
using Facts=std::vector<std::string>;
static Facts facts;
static bool card=false;
static constexpr char db[]="/sd/AMADEUS/facts28.txt",tmpdb[]="/sd/AMADEUS/facts28.tmp",bakdb[]="/sd/AMADEUS/facts28.bak";
static bool store(const char*,const std::string&);
static std::string load(const char*);
static bool save_facts(const Facts& list){
    if(!card){
        std::string data;
        for(auto& f:list){if(!data.empty())data+='\n';data+=f;}
        return store("facts",data);
    }
    return false;
}
static std::string normalized_fact(std::string s){
    for(auto pre:{"请记住，","请记住","记住，","记住","请记得","覚えておいて、"})
        if(s.starts_with(pre)){s.erase(0,strlen(pre));break;}
    while(!s.empty()&&s.front()==' ')s.erase(0,1);
    for(auto end:{" ","。","！","!","."})while(s.ends_with(end))s.resize(s.size()-strlen(end));
    return s;
}
static int fact_slot(const std::string& s){
    if(s.find_first_of(";,")!=s.npos||s.find("，")!=s.npos||s.find("和")!=s.npos)return 0;
    if((s.starts_with("我叫") && !s.starts_with("我叫了") && s.size()<=18)||s.starts_with("我的名字是"))return 1;
    if(s.starts_with("我最喜欢的颜色是")||s.starts_with("我最喜欢的颜色变成了"))return 2;
    if(s.starts_with("我的生日是"))return 3;
    if(s.starts_with("私の名前は"))return 4;
    return 0;
}
static bool private_line(const std::string& s){

    auto lower=s;
    for(char& c:lower)if(c>='A'&&c<='Z')c+='a'-'A';
    for(auto word:{"密码","口令","密钥","验证码","银行卡","身份证","パスワード","暗証番号","password","token","api key","sk-"})
        if(lower.find(word)!=lower.npos)return true;
    return false;
}
static bool safe_fact(const std::string& s){
    return !s.empty() && s.size()<=(card?162:96) && s.find_first_of("\r\n?")==s.npos && s.find("？")==s.npos && !private_line(s);
}
#include "ama_journal.h"
static size_t total_facts(){return card?journal::bank.size():facts.size();}
static void read_facts(){
    struct stat st{};
    card=stat("/sd/AMADEUS",&st)==0;
    journal::archive_enabled=load("archive3")!="0";
    if(card&&!journal::bank.open("/sd/AMADEUS/MEM3")){card=false;}
    if(card && access("/sd/AMADEUS/MEM3/v2.done",F_OK)!=0){
        bool ok=true;
        const char* source=access(db,F_OK)==0?db:bakdb;
        if(auto fp=fopen(source,"rb")){
            char line[110];
            while(fgets(line,sizeof(line),fp)){
                line[strcspn(line,"\r\n")]=0;
                if(*line&&!journal::bank.put(line,2,"",0)){ok=false;break;}
            }
            if(ferror(fp))ok=false;
            fclose(fp);
        }else if(errno!=ENOENT)ok=false;
        if(ok)if(auto done=fopen("/sd/AMADEUS/MEM3/v2.done","wb"))fclose(done);
    }
    auto old=load("facts");
    bool migrated=card;
    for(size_t i=0;i<old.size();){
        auto end=old.find('\n',i);
        auto f=old.substr(i,end-i);
        if(!f.empty()){
            if(card){if(!journal::bank.put(f,2,"",0))migrated=false;}
            else facts.push_back(f);
        }
        if(end==old.npos)break;
        i=end+1;
    }
    if(migrated&&!old.empty())store("facts","");
}
static std::string recall(const std::string& q){
    if(card)return journal::bank.context(q,time(nullptr));
    std::vector<std::pair<int,int>> rank;
    for(int i=0;i<(int)facts.size();++i){
        int score=0;
        for(size_t j=0;j+5<q.size();++j)if((q[j]&192)!=128 && facts[i].find(q.substr(j,6))!=q.npos)++score;
        rank.emplace_back(score,i);
    }
    std::sort(rank.rbegin(),rank.rend());
    if(rank.size()>8)rank.resize(8);
    std::sort(rank.begin(),rank.end(),[](auto a,auto b){return a.second<b.second;});
    std::string s;
    for(auto item:rank)s+=facts[item.second]+"\n";
    return s;
}
static bool update_fact(std::string f,int pos=-1,int kind=2,std::string tags={}){
    if(!f.empty()&&!safe_fact(f))return false;
    if(card){
        auto id=pos<0?0:journal::bank.by_rank(pos);
        if(pos>=0&&!id)return false;
        return journal::bank.put(normalized_fact(f),f.empty()?0:kind,tags,time(nullptr),id,pos>=0&&!f.empty());
    }
    auto next=facts;
    if(pos>=0 && pos<(int)next.size())next.erase(next.begin()+pos);
    if(!f.empty()){
        const auto key=normalized_fact(f);
        if(key.empty())return false;
        int slot=fact_slot(key);
        for(auto it=next.begin();it!=next.end();){
            auto old=normalized_fact(*it);
            if(old==key){if(pos<0)return true;it=next.erase(it);}
            else if(pos<0 && slot && fact_slot(old)==slot)it=next.erase(it);
            else ++it;
        }
        f=key;
        if(next.size()>=(card?300:5))next.erase(next.begin());
        next.push_back(f);
    }
    if(next==facts)return true;
    if(!save_facts(next))return false;
    facts.swap(next);
    return true;
}
static std::atomic<bool> monitor_voice{false},cut{false},dimmer{false};
static std::vector<int16_t> heard;
static std::atomic<int> voice_ms{0};
static std::atomic<unsigned> played_samples{0};
