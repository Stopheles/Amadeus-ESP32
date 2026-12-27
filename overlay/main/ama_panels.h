#pragma once
static lv_obj_t *review_panel,*review_text;
static std::atomic<int> decision{0};
static lv_obj_t *prefs,*book,*wifi28,*keyboard28,*pwd,*keys28,*key_title,*scan_label,*scan_rows[6],*info28,*entry28,*entry_count,*wake_label,*style28,*sleep28,*barge28,*erase28;
static std::atomic<int> volume28{60},light28{100},style{1},sleep_sec{120},interrupt28{0},edit28{-1},mem_action{0};
static std::atomic<bool> dirty28{false},scan28{false},join28{false},wake28{false};
static std::vector<std::string> nearby;
static std::string new_ssid,new_password;
static int scan_page=0,book_index=0;
static uint32_t delete_at=0;
static void show28(lv_obj_t* o){
    lv_obj_remove_flag(o,LV_OBJ_FLAG_HIDDEN);lv_obj_move_foreground(o);
}
static void draw_scan(){
    for(int i=0;i<6;i++){
        int j=i+scan_page*6;
        auto b=lv_obj_get_parent(scan_rows[i]);
        if(j>=(int)nearby.size())lv_obj_add_flag(b,LV_OBJ_FLAG_HIDDEN);
        else{lv_label_set_text(scan_rows[i],nearby[j].c_str());lv_obj_remove_flag(b,LV_OBJ_FLAG_HIDDEN);}
    }
}
static int scan_rc=-1,scan_count=-1;
static std::atomic<bool> scanning{false};
static std::mutex scan_lock;
static std::vector<std::string> cached;
static void perform_scan(){
    wifi_scan_config_t cfg{};
    cfg.scan_time.active.min=100;cfg.scan_time.active.max=180;
    auto& board=Board::GetInstance();
    board.SetPowerSaveLevel(PowerSaveLevel::PERFORMANCE);
    scanning=true;
    scan_rc=esp_wifi_scan_start(&cfg,true);
    if(scan_rc==ESP_OK){
        uint16_t n=48;
        std::vector<wifi_ap_record_t> aps(n);
        scan_rc=esp_wifi_scan_get_ap_records(&n,aps.data());
        if(scan_rc==ESP_OK && n)ama_scan_cache(aps.data(),n);
    }
    vTaskDelay(pdMS_TO_TICKS(80));scanning=false;
    board.SetPowerSaveLevel(PowerSaveLevel::LOW_POWER);
    std::vector<std::string> found;
    {std::lock_guard guard(scan_lock);found=cached;}
    DisplayLockGuard lock(screen());
    if(lock){
        nearby.swap(found);scan_page=0;draw_scan();
        lv_label_set_text(scan_label,scan_rc&&!nearby.empty()?"最近扫描结果":scan_rc?"网络忙，请刷新":nearby.empty()?"未找到加密热点":"选择热点");
    }
}
static void join_network(){
    auto& mgr=SsidManager::GetInstance();
    auto& list=mgr.GetSsidList();
    bool known=false;
    for(auto& n:list)if(n.ssid==new_ssid)known=true;
    if(!known && list.size()>=10){
        DisplayLockGuard lock(screen());
        if(lock)lv_label_set_text(key_title,"已存满 10 个网络");
        new_password.clear();join28=false;return;
    }
    mgr.AddSsid(new_ssid,new_password);
    new_password.clear();
    for(int i=0;i<(int)list.size();i++)if(list[i].ssid==new_ssid){mgr.SetDefaultSsid(i);break;}
    esp_restart();
}
static std::atomic<int> filter_request{0};
static int filter_mode=0,filter_pos=0;
static std::vector<journal::Bank::Hit> filtered;
static std::string filter_name,highlights;
static lv_obj_t *archive_button,*book_hint;
static bool book_blocked(){return mem_action||filter_request||forget;}
static int rank_for(journal::Id id){
    if(!journal::bank.active(id))return -1;
    int n=0;
    for(journal::Id j=0;j<(id-1)/8;j++)n+=__builtin_popcount(journal::bank.idx->active[j]);
    for(journal::Id j=1+(id-1)/8*8;j<id;j++)if(journal::bank.active(j))n++;
    return n;
}
static void draw_book(){
    const int total=filter_mode?int(filtered.size()):int(total_facts());
    if(filter_mode>0 && filter_mode<4 && filter_pos<0 && total && !highlights.empty()){
        book_index=-1;filter_pos=-1;delete_at=0;
        lv_label_set_text_fmt(entry_count,"TF   %d 条精选",total);
        lv_label_set_text(book_hint,filter_name.c_str());lv_label_set_text(entry28,highlights.c_str());
        lv_label_set_text(erase28,"删除");return;
    }
    if(filter_mode){
        filter_pos=std::clamp(filter_pos,0,std::max(0,total-1));
        book_index=total?rank_for(filtered[filter_pos].second):-1;
    }else book_index=total?std::clamp(book_index,0,total-1):-1;
    int current=total?(filter_mode?filter_pos:book_index)+1:0;
    lv_label_set_text_fmt(entry_count,"%s   %d / %d",card?"TF":"NVS",current,total);
    lv_label_set_text(book_hint,filter_mode?filter_name.c_str():"全部记忆");
    std::string line=filter_mode?"没有匹配的记忆":"暂无记忆";
    if(book_index>=0){
        if(card){
            journal::Row row{};
            auto id=journal::bank.by_rank(book_index);
            if(journal::bank.read(id,row)){
                auto date=row.when?journal::date(row.when,2):"旧版导入";
                line=date+"   "+journal::label(row.kind)+"\n\n"+row.text;
            }else line="读取失败";
        }else line=facts[book_index];
    }
    lv_label_set_text(entry28,line.c_str());
    delete_at=0;lv_label_set_text(erase28,"删除");
}
static void browse_all(){
    filter_mode=0;filtered.clear();book_index=int(total_facts())-1;draw_book();
}
static void find_book(int mode,const std::string& query={}){
    auto result=journal::bank.search(query,time(nullptr),true,mode==4?0:mode);
    std::string summary;
    if(mode!=4){
        int lines=0;unsigned kinds=0;
        for(auto& hit:result){
            journal::Row r{};
            if(!journal::bank.read(hit.second,r)||(kinds&(1u<<r.kind)))continue;
            kinds|=1u<<r.kind;
            std::string t=r.text;
            if(t.size()>39)t=journal::clip(t,36)+"…";
            summary+=std::string(journal::label(r.kind))+"   "+t+"\n";
            if(++lines==3)break;
        }
        if(!summary.empty())summary+="\n点下一条查看原文";
    }
    DisplayLockGuard lock(screen());if(!lock)return;
    highlights.swap(summary);
    filtered.swap(result);filter_mode=mode;filter_pos=mode==4?0:-1;
    filter_name=mode==1?"今日回顾":mode==2?"本周回顾":mode==3?"本月回顾":"搜索  "+journal::clip(query,42);
    if(mode==4){menu(true);show28(prefs);show28(book);}
    draw_book();
}
static void period_click(lv_event_t* e){
    if(book_blocked())return;
    std::string key=lv_label_get_text(lv_obj_get_child((lv_obj_t*)lv_event_get_target(e),0));
    if(key=="全部"){browse_all();return;}
    if(!card){lv_label_set_text(book_hint,"未检测到储存卡");return;}
    lv_label_set_text(book_hint,"读取中");
    filter_request=key=="今天"?1:key=="本周"?2:3;
}
static void book_voice(int edit){
    if(book_blocked()||busy||pending)return;
    edit28=edit;
    lv_obj_add_flag(book,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(prefs,LV_OBJ_FLAG_HIDDEN);
    menu(false);pending=true;
}
static void draw_prefs(){
    lv_label_set_text_fmt(info28,"音量  %d        亮度  %d",volume28.load(),light28.load());
    lv_label_set_text(style28,style==0?"字幕关":style==1?"标准字幕":"大字字幕");
    if(sleep_sec)lv_label_set_text_fmt(sleep28,"%d 秒调暗",sleep_sec.load());
    else lv_label_set_text(sleep28,"保持常亮");
    lv_label_set_text(barge28,interrupt28?"语音打断 开":"语音打断 关");
}
static void adjust28(lv_event_t* e){
    auto label=lv_obj_get_child((lv_obj_t*)lv_event_get_target(e),0);
    std::string s=lv_label_get_text(label);
    int by=s.back()=='+'?10:-10;
    if(s.starts_with("音量"))volume28=std::clamp(volume28+by,0,100);
    else light28=std::clamp(light28+by,10,100);
    dirty28=true;draw_prefs();
}
static const char *lower28[]={"1","2","3","4","5","6","7","8","9","0","\n","q","w","e","r","t","y","u","i","o","p","\n","a","s","d","f","g","h","j","k","l","\n","z","x","c","v","b","n","m",".","-","\n","ABC","符号","空格","退格",""};
static const char *upper28[]={"1","2","3","4","5","6","7","8","9","0","\n","Q","W","E","R","T","Y","U","I","O","P","\n","A","S","D","F","G","H","J","K","L","\n","Z","X","C","V","B","N","M",".","-","\n","abc","符号","空格","退格",""};
static const char *sym28[]={"!","@","#","$","%","^","&","*","(",")","\n","_","+","-","=","[","]","{","}","|","\\","\n",":",";","'","\"","<",">","/", "?",".",",","\n","~","`","abc","空格","退格",""};
static void key28(lv_event_t*){
    auto k=lv_buttonmatrix_get_selected_button(keys28);
    if(k==LV_BUTTONMATRIX_BUTTON_NONE)return;
    std::string s=lv_buttonmatrix_get_button_text(keys28,k);
    if(s=="abc"||s=="ABC"||s=="符号")lv_buttonmatrix_set_map(keys28,s=="abc"?lower28:s=="ABC"?upper28:sym28);
    else if(s=="退格")lv_textarea_delete_char(pwd);
    else lv_textarea_add_text(pwd,s=="空格"?" ":s.c_str());
}
template<class Box,class Button> static void make_panels(Box box,Button button){
    auto panel=[&](){
        auto obj=box(lv_layer_top(),0,0,480,800,0x10192b);
        lv_obj_add_flag(obj,LV_OBJ_FLAG_HIDDEN);
        button(obj,16,16,114,0x344664,"返回",[](lv_event_t* e){
            auto o=lv_obj_get_parent((lv_obj_t*)lv_event_get_target(e));
            if(o==keyboard28)lv_textarea_set_text(pwd,"");
            lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);
        });
        return obj;
    };
    auto label=[](lv_obj_t* p,int x,int y,int w,const char* s){
        auto l=lv_label_create(p);lv_obj_set_width(l,w);lv_obj_set_pos(l,x,y);
        lv_obj_set_style_text_align(l,LV_TEXT_ALIGN_CENTER,0);lv_label_set_text(l,s);return l;
    };
    prefs=panel();
    label(prefs,150,31,290,"声音与显示");
    info28=label(prefs,16,110,448,"");
    for(int i=0;i<4;i++)button(prefs,14+114*i,172,108,0x244663,
        i==0?"音量 -":i==1?"音量 +":i==2?"亮度 -":"亮度 +",adjust28);
    style28=button(prefs,16,262,214,0x126c66,"",[](lv_event_t*){
        style=(style+1)%3;dirty28=true;draw_prefs();
        lv_obj_add_flag(sub_box,LV_OBJ_FLAG_HIDDEN);sub_delay=0;
    });
    sleep28=button(prefs,246,262,218,0x126c66,"",[](lv_event_t*){
        sleep_sec=sleep_sec==0?30:sleep_sec==30?120:sleep_sec==120?300:0;dirty28=true;draw_prefs();
    });
    barge28=button(prefs,16,350,214,0x684585,"",[](lv_event_t*){interrupt28=!interrupt28;dirty28=true;draw_prefs();});
    button(prefs,246,350,218,0x684585,"记忆管理",[](lv_event_t*){
        if(!book_blocked()){browse_all();show28(book);}
    });
    wake_label=label(prefs,20,490,440,"轻触主页的说话按钮开始对话");
    label(prefs,24,570,432,"播放时点打断即可接话。连续对话开启时，回答结束后会再等 5 秒。");
    draw_prefs();
    book=panel();
    entry_count=label(book,146,32,305,"");
    const char* tabs[]={"全部","今天","本周","本月"};
    for(int i=0;i<4;i++)button(book,16+i*114,96,106,0x244663,tabs[i],period_click);
    book_hint=label(book,18,180,444,"全部记忆");lv_label_set_long_mode(book_hint,LV_LABEL_LONG_DOT);
    lv_obj_set_height(book_hint,38);
    lv_obj_set_style_text_color(book_hint,lv_color_hex(0x8ad9dc),0);
    entry28=label(book,25,238,430,"");
    button(book,16,470,214,0x344664,"上一条",[](lv_event_t*){if(!book_blocked()){--(filter_mode?filter_pos:book_index);draw_book();}});
    button(book,246,470,218,0x344664,"下一条",[](lv_event_t*){if(!book_blocked()){++(filter_mode?filter_pos:book_index);draw_book();}});
    button(book,16,554,214,0x126c66,"语音搜索",[](lv_event_t*){
        if(!card){lv_label_set_text(book_hint,"搜索需要储存卡");return;}
        book_voice(-2);
    });
    button(book,246,554,218,0x126c66,"语音修改",[](lv_event_t*){if(book_index>=0)book_voice(book_index);});
    archive_button=button(book,16,638,214,0x244663,!card?"未插卡":journal::archive_enabled?"对话存档 开":"对话存档 关",[](lv_event_t*){
        if(!card||journal::archive_change||book_blocked())return;
        journal::archive_change=true;
    });
    erase28=button(book,246,638,218,0x843f50,"删除",[](lv_event_t*){
        if(book_blocked()||book_index<0)return;
        if(delete_at && lv_tick_elaps(delete_at)<3500)mem_action=book_index+1;
        else{delete_at=lv_tick_get();lv_label_set_text(erase28,"确认删除");}
    });
    label(book,16,720,448,"单条删除不影响文字存档");
    review_panel=box(lv_layer_top(),0,0,480,800,0x10192b);
    lv_obj_add_flag(review_panel,LV_OBJ_FLAG_HIDDEN);
    label(review_panel,24,90,432,"确认修改记忆");
    review_text=label(review_panel,32,213,416,"");
    label(review_panel,24,560,432,"30 秒内未确认会保留原文");
    button(review_panel,16,660,214,0x344664,"取消",[](lv_event_t*){decision=-1;});
    button(review_panel,246,660,218,0x126c66,"确认修改",[](lv_event_t*){decision=1;});
    wifi28=panel();
    scan_label=label(wifi28,140,30,320,"扫描中");
    for(int i=0;i<6;i++){
        scan_rows[i]=button(wifi28,16,110+90*i,448,0x243650,"",[](lv_event_t* e){
            if(join28)return;
            for(int k=0;k<6;k++)if(lv_event_get_target(e)==lv_obj_get_parent(scan_rows[k])){
                new_ssid=nearby[scan_page*6+k];
                lv_label_set_text(key_title,new_ssid.c_str());lv_textarea_set_text(pwd,"");show28(keyboard28);
            }
        });
    }
    draw_scan();
    button(wifi28,16,706,214,0x126c66,"刷新",[](lv_event_t*){lv_label_set_text(scan_label,"扫描中");scan28=true;});
    button(wifi28,246,706,218,0x344664,"下一页",[](lv_event_t*){scan_page=(scan_page+1)%std::max(1,((int)nearby.size()+5)/6);draw_scan();});
    keyboard28=panel();
    key_title=label(keyboard28,144,28,316,"");
    pwd=lv_textarea_create(keyboard28);lv_obj_set_pos(pwd,16,140);lv_obj_set_width(pwd,448);
    lv_textarea_set_one_line(pwd,true);lv_textarea_set_password_mode(pwd,true);lv_textarea_set_max_length(pwd,63);
    lv_textarea_set_placeholder_text(pwd,"Wi-Fi 密码");
    keys28=lv_buttonmatrix_create(keyboard28);lv_obj_set_size(keys28,476,380);lv_obj_set_pos(keys28,2,260);
    lv_obj_set_style_pad_all(keys28,3,0);lv_obj_set_style_pad_column(keys28,2,0);
    lv_buttonmatrix_set_map(keys28,lower28);lv_obj_add_event_cb(keys28,key28,LV_EVENT_VALUE_CHANGED,nullptr);
    button(keyboard28,16,704,448,0x126c66,"保存并重启连接",[](lv_event_t*){
        if(join28)return;
        auto s=lv_textarea_get_text(pwd);
        if(strlen(s)<8){lv_label_set_text(key_title,"密码至少 8 位");return;}
        new_password=s;lv_textarea_set_text(pwd,"");join28=true;
    });
}
