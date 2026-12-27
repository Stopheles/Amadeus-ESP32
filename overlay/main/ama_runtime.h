#pragma once
static void wake_message(const char* s){
    DisplayLockGuard lock(screen());
    if(lock)lv_label_set_text(wake_label,s);
}
static void reset_heard(){
    std::lock_guard guard(capture_lock);heard.clear();voice_ms=0;
}
static void settings_tick(){
    static int previous=-1;
    if(dirty28.exchange(false)){
        auto c=Board::GetInstance().GetAudioCodec();
        if(c->output_volume()!=volume28)c->SetOutputVolume(volume28);
        char options[64];
        snprintf(options,sizeof(options),"%d %d %d %d",light28.load(),style.load(),sleep_sec.load(),interrupt28.load());
        if(!store("options",options))wake_message("设置保存失败");
    }
    int brightness=dimmer&&!busy?5:light28.load();
    if(previous!=brightness){
        Board::GetInstance().GetBacklight()->SetBrightness(brightness);
        previous=brightness;
    }
    if(join28)join_network();
    if(scan28.exchange(false))perform_scan();
    if(journal::archive_change){
        bool next=!journal::archive_enabled;
        bool ok=store("archive3",next?"1":"0");
        if(ok)journal::archive_enabled=next;
        DisplayLockGuard lock(screen());
        if(lock)lv_label_set_text(archive_button,!ok?"保存失败":next?"对话存档 开":"对话存档 关");
        journal::archive_change=false;
    }
    if(filter_request){find_book(filter_request.load());filter_request=0;}
    if(mem_action){
        bool ok=update_fact("",mem_action-1);
        DisplayLockGuard lock(screen());
        if(lock){
            if(ok && filter_mode && !filtered.empty()){filtered.erase(filtered.begin()+filter_pos);highlights.clear();}
            draw_book();if(!ok)lv_label_set_text(erase28,"失败");
        }
        mem_action=0;
    }
 }
static void init28(){
    read_facts();
    volume28=Board::GetInstance().GetAudioCodec()->output_volume();
    int a,b,c,d;
    if(sscanf(load("options").c_str(),"%d %d %d %d",&a,&b,&c,&d)==4){
        light28=std::clamp(a,10,100);style=std::clamp(b,0,2);
        sleep_sec=std::clamp(c,0,300);interrupt28=d==1;
    }
}
