#pragma once
// The directory is private to this version. Records and chain links are immutable.
// Every committed row is one sector. A checkpoint is just a rebuildable cache.
namespace journal {
using Id=uint32_t;
constexpr Id maxrows=262144, perfile=2048;
constexpr unsigned buckets=32768,terms=40;
struct Row {
    Id id,when,replaces;
    uint8_t kind,count,slot,reserved;
    Id prev[terms];
    uint16_t key[terms];
    char text[164],tags[88];
    uint32_t crc;
};
static_assert(sizeof(Row)==512);
struct Index {
    Id end,live,slots[8];
    Id head[buckets];
    uint8_t active[maxrows/8];
    uint32_t crc;
};
static uint32_t check(const void* data,size_t sz){
    return esp_rom_crc32_le(0,(const uint8_t*)data,sz-4);
}
static uint32_t hash(std::string_view s){
    uint32_t h=2166136261u;
    for(unsigned char c:s)h=(h^c)*16777619u;
    return h^(h>>16);
}
static std::string date(Id t,int mode=0){
    if(t<1700000000)return "unknown";
    time_t local=(time_t)t+28800;
    struct tm tm{};gmtime_r(&local,&tm);
    char b[32];
    strftime(b,sizeof(b),mode==1?"%Y-%m":mode==2?"%Y-%m-%d %H:%M":"%Y-%m-%d",&tm);
    return b;
}
static std::string lower(std::string s){
    for(char& c:s)if(c>='A'&&c<='Z')c+='a'-'A';
    return s;
}
static std::string clip(std::string s,size_t n){
    if(s.size()<=n)return s;
    while(n && (s[n]&192)==128)--n;
    s.resize(n);return s;
}
static bool is_giver_story(std::string_view s){
    return s.starts_with("关于他｜")||s.starts_with("礼物｜")||s.starts_with("送礼人");
}
static const char* label(unsigned k){
    static const char* names[]={"删除","档案","偏好","经历","心情","计划","话题","日记"};
    return names[k<=7?k:6];
}
using Keys=std::vector<uint16_t>;
static void push(Keys& keys,std::string_view token){
    auto k=(uint16_t)(hash(token)%buckets);
    if(keys.size()<terms && std::find(keys.begin(),keys.end(),k)==keys.end())keys.push_back(k);
}
static void tokens(Keys& keys,const std::string& raw){
    auto s=lower(raw);
    for(auto word:{"他爱","他会","他玩","他的兴趣","他是","他平常","他在忙","他最","他有什么","他擅长","他对","说说我的男友","男友","我家那位","他喜欢","关于他","说说他","讲讲他","他有","他想","他平时","他在","他给","他为","他怎么","他做","他的","送礼人","谁做","谁把","谁送","谁给","礼物","送我","制作人","制作故事","做出来","怎么来的","怎么诞生","男朋友","我对象","他做","他为我","他给我","他怎么","who made","who built","gift","boyfriend","プレゼント","誰が","彼氏"}){
        if(s.find(word)!=s.npos){push(keys,"gift-origin");break;}
    }
    // Shared multilingual & hypernym category vocabulary for sub-millisecond associative lookup.
    static const char* lex[][6]={
        {"考试","exam","試験","テスト","模考","测验"},{"生日","birthday","誕生日","生まれ","生辰","庆生"},
        {"名字","name","名前","我叫","称呼","昵称"},{"喜欢","favorite","好き","like ","偏好","爱吃"},
        {"颜色","color","色は","colour","配色","色调"},{"猫","cat","ねこ","ネコ","小猫","猫咪"},
        {"狗","dog","いぬ","イヌ","小狗","修勾"},{"宠物","pet","ペット","猫","狗","毛孩子"},
        {"工作","work","仕事","job ","上班","加班"},{"旅行","trip","travel","旅游","出游","出去玩"},
        {"学校","school","大学","college","学院","研究所"},{"朋友","friend","友達","友人","闺蜜","室友"},
        {"咖啡","coffee","コーヒー","カフェ","拿铁","美式"},{"奶茶","milk tea","タピオカ","果茶","杨枝甘露","柠檬茶"},
        {"饮料","drink","飲み物","beverage","奶茶","咖啡"},{"水果","fruit","果物","フルーツ","草莓","杨梅"},
        {"水果","蓝莓","车厘子","樱桃","芒果","水蜜桃"},{"水果","苹果","西瓜","葡萄","橘子","榴莲"},
        {"美食","food","食べ物","零食","火锅","烧烤"},{"甜品","dessert","スイーツ","蛋糕","冰淇淋","巧克力"},
        {"心情","mood","気分","feeling","开心","难过"},{"心情","焦虑","紧张","烦躁","委屈","累"},
        {"计划","plan","予定","打算","安排","待办"},{"家乡","hometown","故郷","老家","家里","爸妈"},
        {"草莓","strawberr","いちご","イチゴ","莓","berry"},{"音乐","music","音楽","歌曲","听歌","歌单"},
        {"游戏","game","ゲーム","打游戏","开黑","steam"},{"动漫","anime","アニメ","番剧","二次元","漫画"},
        {"电影","movie","映画","film","追剧","看剧"},{"学习","study","勉強","复习","作业","论文"},
        {"睡眠","sleep","睡眠","熬夜","失眠","早睡"},{"运动","sport","運動","健身","跑步","羽毛球"}
    };
    for(auto& row:lex)for(auto w:row)if(w&&*w&&s.find(w)!=s.npos){push(keys,row[0]);break;}
    size_t last=s.npos;
    for(size_t i=0;i<s.size() && keys.size()<terms;){
        size_t a=i++;
        if((unsigned char)s[a]<128){
            last=s.npos;
            if(!isalnum((unsigned char)s[a]))continue;
            while(i<s.size()&&isalnum((unsigned char)s[i]))++i;
            auto word=s.substr(a,i-a);
            if(word.size()>1 && word!="the" && word!="is" && word!="my" && word!="what" && word!="you")push(keys,word);
        }else{
            while(i<s.size() && (s[i]&192)==128)++i;
            if(last!=s.npos)push(keys,std::string_view(s).substr(last,i-last));
            if(i==s.size()&&last==s.npos)push(keys,std::string_view(s).substr(a,i-a));
            last=a;
        }
    }
}
static void time_keys(Keys& k,Id t){
    push(k,date(t));push(k,date(t,1));push(k,"w"+std::to_string(((t+28800)/86400+3)/7));
}
static bool durable(FILE* fp){
    bool ok=fflush(fp)==0 && fsync(fileno(fp))==0;
    return fclose(fp)==0&&ok;
}
struct Bank {
    std::string dir;
    Index* idx=nullptr;
    bool ready=false;
    unsigned dirty_writes=0;
    ~Bank(){if(idx)heap_caps_free(idx);}
    std::string part(Id id)const{
        char b[24];snprintf(b,sizeof(b),"/m%04u.bin",unsigned((id-1)/perfile));return dir+b;
    }
    bool active(Id id)const{
        return idx&&id&&id<=idx->end&&(idx->active[(id-1)/8]&(1<<((id-1)&7)));
    }
    Id size()const{return idx?idx->live:0;}
    bool valid(const Row& r,Id id)const{
        return r.id==id&&r.count<=terms&&r.kind<=7&&r.slot<8&&r.replaces<id&&
            !r.text[163]&&!r.tags[87]&&r.crc==check(&r,sizeof r);
    }
    bool read(Id id,Row& r)const{
        if(!idx||!id||id>idx->end)return false;
        auto f=fopen(part(id).c_str(),"rb");if(!f)return false;
        bool ok=fseek(f,((id-1)%perfile)*sizeof r,SEEK_SET)==0 && fread(&r,sizeof r,1,f)==1;
        fclose(f);return ok&&valid(r,id);
    }
    void apply(const Row& r){
        if(active(r.replaces)){
            idx->active[(r.replaces-1)/8]&=~(1<<((r.replaces-1)&7));--idx->live;
            for(auto& s:idx->slots)if(s==r.replaces)s=0;
        }
        idx->end=r.id;
        if(!r.kind)return;
        idx->active[(r.id-1)/8]|=1<<((r.id-1)&7);++idx->live;
        if(r.slot)idx->slots[r.slot]=r.id;
        for(int i=0;i<r.count;i++)idx->head[r.key[i]%buckets]=r.id;
    }
    bool checkpoint(){
        if(!idx)return false;
        auto path=dir+"/cache.idx",tmp=dir+"/cache.new";
        auto fp=fopen(tmp.c_str(),"wb");if(!fp)return false;
        idx->crc=check(idx,sizeof *idx);
        bool ok=fwrite(idx,sizeof *idx,1,fp)==1;
        if(!durable(fp)||!ok)return false;
        remove(path.c_str());
        if(rename(tmp.c_str(),path.c_str())!=0)return false;
        dirty_writes=0;return true;
    }
    bool open(std::string base){
        ready=false;dir=base;
        if(mkdir(dir.c_str(),0700)!=0&&errno!=EEXIST)return false;
        if(!idx)idx=(Index*)heap_caps_malloc(sizeof(Index),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        if(!idx)return false;
        memset(idx,0,sizeof *idx);
        if(auto f=fopen((dir+"/cache.idx").c_str(),"rb")){
            bool ok=fread(idx,sizeof *idx,1,f)==1&&idx->end<=maxrows&&idx->crc==check(idx,sizeof *idx);
            fclose(f);Row r{};
            if(!ok||(idx->end&&!read(idx->end,r)))memset(idx,0,sizeof *idx);
        }
        auto old=idx->end;
        while(idx->end<maxrows){
            auto path=part(idx->end+1);
            auto f=fopen(path.c_str(),"rb");
            if(!f){if(errno!=ENOENT)return false;break;}
            size_t offset=idx->end%perfile;
            if(fseek(f,offset*sizeof(Row),SEEK_SET)){fclose(f);return false;}
            Row r{};
            for(;offset<perfile;++offset){
                auto n=fread(&r,1,sizeof r,f);
                if(n==0&&feof(f))break;
                if(n!=sizeof r||!valid(r,idx->end+1)){fclose(f);return false;}
                apply(r);
                if(offset%128==127)vTaskDelay(1);
            }
            fclose(f);
            if(offset<perfile)break;
        }
        dirty_writes=idx->end-old;
        if(dirty_writes>=256)checkpoint();
        ready=true;return true;
    }
    Id by_rank(int rank)const{
        if(!idx||rank<0||rank>=(int)idx->live)return 0;
        for(Id j=0;j<(idx->end+7)/8;j++){
            int n=__builtin_popcount(idx->active[j]);
            if(rank>=n){rank-=n;continue;}
            for(unsigned k=0;k<8;k++)if(idx->active[j]&(1<<k))if(rank--==0)return j*8+k+1;
        }
        return 0;
    }
    void make(Row& r,const std::string& txt,int kind,const std::string& tags,Id when,Id replace=0,int slot=0){
        memset(&r,0,sizeof r);
        r.id=idx->end+1;r.when=when;r.kind=kind;r.replaces=replace;r.slot=slot;
        if(kind){
            strlcpy(r.text,txt.c_str(),sizeof r.text);strlcpy(r.tags,clip(tags,87).c_str(),sizeof r.tags);
            Keys keys;keys.reserve(terms);
            push(keys,"="+txt);time_keys(keys,when);push(keys,"#"+std::to_string(kind));
            tokens(keys,r.tags);tokens(keys,txt);
            for(auto k:keys){
                r.key[r.count]=k;r.prev[r.count]=idx->head[k];r.count++;
            }
        }
        r.crc=check(&r,sizeof r);
    }
    bool append(const Row& r){
        if(!ready||r.id>maxrows||!valid(r,idx->end+1))return false;
        auto fp=fopen(part(r.id).c_str(),"ab");if(!fp)return false;
        bool ok=!fseek(fp,0,SEEK_END)&&ftell(fp)==long((r.id-1)%perfile*sizeof r)&&fwrite(&r,sizeof r,1,fp)==1;
        if(!durable(fp)||!ok){ready=false;return false;}
        apply(r);++dirty_writes;if(idx->end%256==0)checkpoint();
        return true;
    }
    Id previous(const Row& r,uint16_t key)const{
        for(int i=0;i<r.count;i++)if(r.key[i]==key&&r.prev[i]<r.id)return r.prev[i];
        return 0;
    }
    bool put(std::string txt,int kind,std::string tags,Id when,Id replace=0,bool keep_old_kind=false){
        if(!ready||txt.size()>163||(replace&&!active(replace)))return false;
        Row r{};
        int slot=0;
        if(kind){
            if(txt.empty())return false;
            if(!replace){
                auto k=uint16_t(hash("="+txt)%buckets);
                Id id=idx->head[k];
                for(int i=0;id&&i<32;i++){
                    if(!read(id,r))return false;
                    if(active(id)&&txt==r.text&& (kind<=2 || date(when)==date(r.when)))return true;
                    id=previous(r,k);
                }
                slot=fact_slot(txt);
                if(slot)replace=idx->slots[slot];
            }else{
                if(!read(replace,r))return false;
                if(keep_old_kind)kind=r.kind;
                slot=fact_slot(txt);
                if(slot&&idx->slots[slot]&&idx->slots[slot]!=replace)return false;
            }
        }
        make(r,txt,kind,tags,when,replace,slot);
        return append(r);
    }
    using Hit=std::pair<int,Id>;
    std::vector<Hit> search(std::string q,Id now,bool browse=false,int forcedPeriod=0)const{
        std::vector<Hit> hits;
        if(!ready||!size())return hits;
        q=lower(normalized_fact(q));
        auto has=[&](const char* a,const char* b,const char* c){return q.find(a)!=q.npos||q.find(b)!=q.npos||q.find(c)!=q.npos;};
        Keys keys;
        std::string period;
        int day=has("前天","day before yesterday","一昨日")?2:has("昨天","yesterday","昨日")?1:0;
        if(forcedPeriod==1||day||has("今天","today","今日"))period=date(now-day*86400);
        if(forcedPeriod==2||has("本周","this week","今週")||has("上周","last week","先週"))
            period="w"+std::to_string(((now+28800)/86400+3)/7-(has("上周","last week","先週")?1:0));
        if(forcedPeriod==3||has("本月","this month","今月"))period=date(now,1);
        if(has("上个月","last month","先月")||q.find("上月")!=q.npos){
            auto d=date(now);if(d.size()==10)period=date(now-atoi(d.c_str()+8)*86400,1);
        }
        for(size_t i=0;i+10<=q.size();i++)if(q[i]=='2'&&q[i+4]=='-'&&q[i+7]=='-'){period=q.substr(i,10);break;}
        if(!period.empty())push(keys,period);
        if(has("计划","plan","予定")||has("待办","todo","明天"))push(keys,"#5");
        if(has("心情","mood","気分"))push(keys,"#4");
        if(has("上次","last time","前回")||has("聊过","talked","話した")||has("日记","diary","日記")){push(keys,"#7");push(keys,"#6");}
        if(!forcedPeriod){
            if(browse && !q.empty())push(keys,"="+q);
            tokens(keys,q);
        }
        const bool dated=!period.empty();
        if(keys.size()>12)keys.resize(12);
        std::vector<Id> visited;
        const bool about_giver=std::find(keys.begin(),keys.end(),uint16_t(hash("gift-origin")%buckets))!=keys.end();
        bool origin=has("礼物","谁做","谁送")||has("制作","谁给","怎么来的");
        auto score_row=[&](const Row& r){
            Id id=r.id;
            if(!active(id)||!r.kind||std::find(visited.begin(),visited.end(),id)!=visited.end())return;
            visited.push_back(id);
            if(dated && period!=date(r.when) && period!=date(r.when,1) &&
               period!="w"+std::to_string(((r.when+28800)/86400+3)/7))return;
            int match=0;
            for(auto k:keys)for(int i=0;i<r.count;i++)if(r.key[i]==k){match++;break;}
            auto text=lower(r.text);
            if(!browse&&!about_giver&&(text.starts_with("送礼人")||text.starts_with("关于他｜")||text.starts_with("礼物｜"))){
                bool relevant=false;
                for(auto w:{"竖屏","屏幕","音色","配音","声音","声线","双语","字幕","眨眼","唤醒","储存卡","开源","红莉栖","voice","screen","subtitles","音声","縦画面"}){
                    if(q.find(w)!=q.npos&&(text.find(w)!=text.npos||std::string_view(r.tags).find(w)!=std::string_view::npos)){relevant=true;break;}
                }
                if((text.starts_with("送礼人平时")||text.starts_with("关于他｜"))){
                    auto tags=lower(r.tags);
                    for(size_t a=0;a<tags.size();){
                        auto b=tags.find(' ',a);auto word=tags.substr(a,b-a);
                        if(word.size()>=3&&q.find(word)!=q.npos){relevant=true;break;}
                        if(b==tags.npos)break;
                        a=b+1;
                    }
                }
                if(!relevant)return;
            }
            bool exact=!q.empty()&&text==q;
            bool substring=!q.empty()&&text.find(q)!=q.npos;
            if(browse && !dated && !substring){
                Keys words;tokens(words,r.tags);tokens(words,text);
                bool real=false;
                for(auto k:keys)if(std::find(words.begin(),words.end(),k)!=words.end()){real=true;break;}
                if(!real && !has("计划","plan","予定")&&!has("心情","mood","気分")&&!has("上次","last time","前回"))return;
            }
            if(!match&&!r.slot&&(idx->end-id>=4||(std::string_view(r.text).starts_with("送礼人")||std::string_view(r.text).starts_with("关于他｜")||std::string_view(r.text).starts_with("礼物｜"))))return;
            int age=now>r.when?(now-r.when)/86400:0;
            int score=match*15+(r.slot?10:r.kind==7?6:r.kind==5?5:r.kind<=2?3:0)+std::max(0,7-age);
            if(r.kind==4&&age>2&&!dated&&!match)return;
            if(about_giver&&(text.starts_with("送礼人")||text.starts_with("关于他｜")||text.starts_with("礼物｜"))&&(text.starts_with("送礼人平时")||text.starts_with("关于他｜"))!=origin)score+=25;
            if(exact)score+=500;else if(substring)score+=60;
            if(dated&&(r.kind==6||r.kind==7))score+=(r.kind==7?18:3);
            hits.emplace_back(score,id);
        };
        Row r{};
        unsigned reads=0;
        for(auto k:keys){
            Id id=idx->head[k];
            for(int n=0;id&&n<(browse?64:dated?24:about_giver&&k==hash("gift-origin")%buckets?128:8)&&reads<144;n++){
                if(!read(id,r))break;
                reads++;score_row(r);id=previous(r,k);
            }
        }
        if(!browse&&!dated){
            for(auto id:idx->slots)if(active(id)&&read(id,r))score_row(r);
            for(Id i=idx->end;i&&i+5>idx->end;--i)if(active(i)&&read(i,r))score_row(r);
        }
        std::sort(hits.rbegin(),hits.rend());
        if(hits.size()>(browse?24:10))hits.resize(browse?24:10);
        return hits;
    }
    std::string context(const std::string& q,Id now)const{
        auto hits=search(q,now);
        Row r{};
        if(ready&&idx&&idx->end){
            int pinned=0,scanned=0;
            for(Id id=idx->end;id&&scanned<64&&pinned<2;--id){
                if(!active(id))continue;
                ++scanned;
                if(std::any_of(hits.begin(),hits.end(),[id](auto h){return h.second==id;}))continue;
                if(!read(id,r)||is_giver_story(r.text))continue;
                int age=now>r.when?(now-r.when)/86400:0;
                if((r.kind==5&&age<=14)||(r.kind==4&&age<=2)){
                    hits.emplace_back(1,id);++pinned;
                }
            }
        }
        std::string result="Now (UTC+8): "+date(now,2)+"\n";
        std::sort(hits.begin(),hits.end(),[](auto a,auto b){return a.second<b.second;});
        for(auto h:hits)if(read(h.second,r)){
            std::string pre=is_giver_story(r.text)?"":"[#"+std::to_string(r.id)+"] ";
            auto line=pre+date(r.when,2)+" "+label(r.kind)+" "+r.text+"\n";
            if(line.size()+result.size()<=1900)result+=line;
        }
        return result;
    }
};
static Bank bank;
static bool archive_enabled=true;
static std::atomic<bool> archive_change{false};
static bool archive(const std::string& question,const std::string& answer,Id now,Bank& target=bank){
    if(!archive_enabled)return true;
    auto path=target.dir+"/d"+date(now)+".jsonl";
    auto j=cJSON_CreateObject();
    if(!j)return false;
    cJSON_AddNumberToObject(j,"time",now);cJSON_AddStringToObject(j,"user",question.c_str());
    cJSON_AddStringToObject(j,"assistant",answer.c_str());
    auto str=cJSON_PrintUnformatted(j);cJSON_Delete(j);
    if(!str)return false;
    auto fp=fopen(path.c_str(),"ab");
    bool ok=false;
    if(fp){int n=fprintf(fp,"%s\n",str);ok=durable(fp)&&n>0;}
    cJSON_free(str);return ok;
}
static bool clear_bank(Bank& target=bank){
    if(!target.ready)return false;
    auto path=target.dir;
    auto dp=opendir(path.c_str());if(!dp)return false;
    bool ok=true;
    while(auto ent=readdir(dp)){
        std::string n=ent->d_name;
        n=lower(n);
        if((n.size()==9&&n.starts_with("m")&&n.ends_with(".bin"))||
            (n.starts_with("d")&&n.ends_with(".jsonl"))||n=="cache.idx"||n=="cache.new"){
            if(remove((path+"/"+ent->d_name).c_str())!=0)ok=false;
        }
    }
    closedir(dp);
    if(ok){memset(target.idx,0,sizeof(Index));target.dirty_writes=0;}
    else target.ready=false;
    return ok;
}
static bool compact_bank(Bank& target=bank){
    if(!target.ready||!target.idx)return false;
    if(target.idx->end==target.idx->live)return target.dirty_writes?target.checkpoint():true;
    const auto tmp=target.dir+"/compact.tmp";
    mkdir(tmp.c_str(),0700);
    Bank stage;
    if(!stage.open(tmp))return false;
    clear_bank(stage);
    const Id expected=target.size(),old_end=target.idx->end;
    Row r{};bool ok=true;
    for(Id rank=0;ok&&rank<expected;++rank){
        Id id=target.by_rank(rank);
        if(!id||!target.read(id,r)){ok=false;break;}
        Row nr{};
        stage.make(nr,r.text,r.kind,r.tags,r.when,0,fact_slot(r.text));
        ok=stage.append(nr);
        if(rank%64==63)vTaskDelay(1);
    }
    if(ok)ok=stage.size()==expected&&stage.checkpoint();
    if(!ok){clear_bank(stage);rmdir(tmp.c_str());return false;}
    const unsigned new_parts=expected?unsigned((expected-1)/perfile)+1:0;
    const unsigned old_parts=old_end?unsigned((old_end-1)/perfile)+1:0;
    for(unsigned p=0;p<new_parts;++p){
        char b[24];snprintf(b,sizeof(b),"/m%04u.bin",p);
        remove((target.dir+b).c_str());
        if(rename((tmp+b).c_str(),(target.dir+b).c_str())!=0)ok=false;
    }
    for(unsigned p=new_parts;p<old_parts;++p){
        char b[24];snprintf(b,sizeof(b),"/m%04u.bin",p);
        remove((target.dir+b).c_str());
    }
    remove((target.dir+"/cache.idx").c_str());
    if(rename((tmp+"/cache.idx").c_str(),(target.dir+"/cache.idx").c_str())!=0)ok=false;
    clear_bank(stage);rmdir(tmp.c_str());
    return ok&&target.open(target.dir)&&target.size()==expected&&target.idx->end==expected;
}
}
namespace journal {
static std::string selftest(){
    if(!bank.ready)return "card not ready";
    std::string path="/sd/AMADEUS/checktmp";
    if(mkdir(path.c_str(),0700))return "skip existing";
    Bank t;Id now=time(nullptr);
    if(!t.open(path))return "init failed";
    bool a=t.put("我的名字是小海",1,"",now-86400)&&t.put("我的名字是小云",1,"",now)&&
        t.put("我的名字是小云",1,"",now)&&t.size()==1;
    bool b=t.put("下周有一场考试",5,"exam 試験",now-86400)&&t.put("喜欢草莓",2,"strawberry いちご",now);
    bool c=t.checkpoint()&&t.open(path)&&t.size()==3&&t.context("昨天",now).find("考试")!=std::string::npos;
    auto en=t.search("exam",now,true),ja=t.search("いちご",now,true);
    bool d=!en.empty()&&!ja.empty()&&en[0].second==3&&ja[0].second==4;
    bool e=t.put("喜欢苹果",2,"",now,4)&&t.put("",0,"",now,3)&&t.open(path)&&t.size()==2&&t.context("苹果",now).find("草莓")==std::string::npos;
    bool f=archive("test","test",now,t)&&clear_bank(t)&&t.open(path)&&t.size()==0;
    bool g=rmdir(path.c_str())==0;
    return std::string("profile/event/date/i18n/edit/archive/cleanup ")+std::to_string(a)+std::to_string(b)+std::to_string(c)+std::to_string(d)+std::to_string(e)+std::to_string(f)+std::to_string(g);
}
[[maybe_unused]] static std::string stress(){
    if(!card||!bank.ready)return "no card";
    uint64_t total=0,avail=0;
    if(esp_vfs_fat_info("/sd",&total,&avail)!=ESP_OK||avail<100*1024*1024)return "low space";
    const std::string path="/sd/AMADEUS/test3tmp";
    if(mkdir(path.c_str(),0700)!=0)return "skip existing";
    Bank test;
    bool ok=test.open(path);
    auto t0=esp_timer_get_time();
    constexpr Id N=100000;
    auto buf=(Row*)heap_caps_malloc(32*sizeof(Row),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(!buf)ok=false;
    // Batch the synthetic workload only. Same row format and indexing as live records.
    FILE* fp=nullptr;int used=0;
    Id now=time(nullptr);
    for(Id i=1;ok&&i<=N;i++){
        if(!fp)fp=fopen(test.part(i).c_str(),"wb");
        if(!fp){ok=false;break;}
        auto& r=buf[used++];
        std::string word="fixture"+std::to_string(i);
        test.make(r,word,3,"",now-((N-i)/100)*86400);
        test.apply(r);
        if(used==32||i==N){
            ok=fwrite(buf,sizeof(Row),used,fp)==(size_t)used;
            used=0;
        }
        if(i%perfile==0||i==N){
            ok=durable(fp)&&ok;fp=nullptr;
            if(ok&&i%8192==0)ok=test.checkpoint();
        }
        if(i%256==0)vTaskDelay(1);
        if(i%5000==0){printf("BENCH %lu\n",(unsigned long)i);fflush(stdout);}
    }
    if(fp)fclose(fp);
    if(buf)heap_caps_free(buf);
    auto t1=esp_timer_get_time();
    if(ok)ok=test.open(path)&&test.size()==N;
    auto t2=esp_timer_get_time();
    int found=0;
    if(ok)for(Id id:{Id(1),Id(241),Id(18239),Id(71894),N}){
        auto hits=test.search("fixture"+std::to_string(id),now,true);
        if(!hits.empty()&&hits.front().second==id)++found;
        else printf("BENCH miss %lu actual %lu\n",(unsigned long)id,(unsigned long)(hits.empty()?0:hits.front().second));
    }
    auto t3=esp_timer_get_time();
    if(ok)ok=test.put("fixtureupdate",3,"",now,100)&&test.put("",0,"",now,101)&&test.open(path)&&test.size()==N-1&&!test.active(100)&&!test.active(101)&&test.active(N+1);
    bool cleaned=true;
    for(Id i=1;i<=N;i+=perfile)if(remove(test.part(i).c_str())&&errno!=ENOENT)cleaned=false;
    remove((path+"/cache.idx").c_str());remove((path+"/cache.new").c_str());
    if(rmdir(path.c_str())&&errno!=ENOSYS){if(remove(path.c_str()))cleaned=false;}
    return std::string(ok?"OK":"FAIL")+" written="+std::to_string(test.idx?test.idx->end:0)+" found="+std::to_string(found)+"/5 write_s="+std::to_string((t1-t0)/1000000)+" open_ms="+std::to_string((t2-t1)/1000)+" five_ms="+std::to_string((t3-t2)/1000)+" cleanup="+std::to_string(cleaned)+" card_MB="+std::to_string(total/1000000);
}
}

