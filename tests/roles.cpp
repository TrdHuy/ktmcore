#include <ktmcore/session/roles.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
int main(int argc, char**) {
    require(villages("1: -2 :+3").size()==3 && villages("0:2147483648").empty(),"villages");
    require(create_role("x",1,"  a  ",3,2)=="x:1:0:a$:3:2","create format");
    require(creation_result("-7:2200").seconds==2 && creation_result("-3").error==NameError::invalid,
            "creation result");
    require(list_error("-2:x")==GateError::full && list_error("-1")==GateError::none,"list rejection");
    require(init_error(-40,0).error==GateError::wait && init_error(-80,123).minutes==2,"init error");
    require(play_error(false,5)==PlayError::missing && play_error(true,7)==PlayError::none &&
            play_error(true,0)==PlayError::none,"play entry accepted");
    require(play_error(true,-10)==PlayError::locked && play_error(true,-70)==PlayError::suspended &&
            play_error(true,-30)==PlayError::second_password && play_error(true,-40)==PlayError::wait &&
            play_error(true,-60)==PlayError::reload && play_error(true,-2)==PlayError::invalid &&
            play_error(true,-20)==PlayError::invalid,"play entry rejected");
    require(fatal(PlayError::locked) && fatal(PlayError::missing) && fatal(PlayError::invalid) &&
            !fatal(PlayError::wait) && !fatal(PlayError::reload) && !fatal(PlayError::none),"fatal play errors");
    for (auto source : {"","0:x","1:1$0$2$a$4$5$1_2_3_4_5","1:bad|2$0$1$b$2$4$_",
                        "1:1$1$1$a$2$0$|2$0$1$b$3$0$|3$1$1$c$5$1$|4$1$4$d$4$0$|5$0$3$e$5$0$",
                        "1:2147483648$0$1$a$4$0$","1:1$0$1$a$4$9223372036854775808$",
                        "1:1$0$1$a$4$0$0_0_x_0_0","1:1$0$1$a$4$-9223372036854775808$0_1_2_3_4"}) {
        auto roster=Roster::parse(source);
        const auto choices=roster.choices();
        if (roster.rows().size()==5)
            require(roster.selected(3)==5 && choices[3].sex==1 && choices[3].name=="e","last toggle vs preview");
        if (argc>1) {
            std::cout<<roster.rows().size();
            for (int i=0;i<4;++i) std::cout<<' '<<roster.selected(i);
            for (const auto& entry: choices) std::cout<<' '<<entry.name<<','<<entry.sex<<','<<entry.level;
            std::cout<<'\n';
        }
    }
    RoleGate gate;
    gate.start(10);
    for (int now : {0,120009,120010,121010,240010,360010}) {
        auto state=gate.check(now);
        if (argc>1) std::cout << static_cast<int>(state) << '\n';
        if (now==240010) gate.acknowledge(now);
    }
    RoleGate early;
    early.start(-120000+500);
    require(early.check(500) == GateAction::ping, "start before zero");
    early.acknowledge(600);
    require(early.check(120499) == GateAction::none && early.check(120500) == GateAction::ping, "next period");
    for (auto revision : {"v123","-1","v2147483647","v2147483648","junk","v00000000099"}) {
        Release release(1,revision);
        release.receive("1:2");
        require(!release.take_warning(),"echo");
        release.receive("1:2:3");
        require(release.take_warning() && !release.take_warning(),"one warning");
        if (argc>1) std::cout<<release.report(9)<<'\n';
    }
}
