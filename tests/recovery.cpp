#include <ktmcore/session/recovery.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
int main(int argc,char**) {
    for (auto s:{U"",U" ",U".@x.y",U"aa@b.c",U"x@b.c\n",U" x@b.c",U"x@b.c.d",U"x@.c",U"a@b .d",
                 U"1234567",U"123456",U"1234567890123456789012",U"12345678901234567890123",U"+1 123-1234567",
                 U"+1 (123) 123-4567",U"(123) 1234567",U"(1 1234567",U".......",U"-------",U"١٢٣٤٥٦٧",
                 U"Abc1!😀",U"Abc11!😀",U"ABCDEFG!",U"abcdefg!",U"ABCDEFG\\"})
        if (argc>1) std::cout<<contact_email(s)<<" "<<phone(s)<<" "<<valid_secret(s)<<"\n";
    Recovery r;
    Form f{U"testuser",U"a@b.c",U"1234567",U"ABCDEFG!",U"ABCDEFG!"};
    require(r.begin(Mode::recover,f).page==Page::local,"start");
    require(r.renew(U"012345",{4,1,3}) && r.local(U"413").error==FormError::answer,"slot order");
    require(r.local(U"134").page==Page::submit && r.local(U"134").page==Page::none,"lock");
    require(r.complete(200,"sample").page==Page::email,"email");
    require(r.confirm(U" ","sample").error==FormError::empty &&
        r.confirm(U"1","wrong").error==FormError::answer,"verify");
    require(r.confirm(U"2","sample").page==Page::submit && r.complete(200).page==Page::replace,"verified");
    require(r.begin(Mode::replace,f).page==Page::submit && r.complete(200).page==Page::done,"replaced");
    require(r.begin(Mode::registration,f).page==Page::local &&
            r.renew(U"ABCDEF",{2,1,0}) && r.local(U"ABC").page==Page::submit &&
            r.complete(0).page==Page::done,"registered");
    f.repeat=U"bad";
    require(r.begin(Mode::registration,f).error==FormError::mismatch,"repeat");
}
