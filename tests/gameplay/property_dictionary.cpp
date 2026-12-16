#include <ktmcore/gameplay/property_dictionary.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;

int main() {
    PropertyDictionary map, patch;
    PropertyDefinitions defs{{1315,{"bonus"}},{178,{"power"}}};
    auto first = std::make_shared<Modifier>(Modifier{{2,3,4}});
    auto next = std::make_shared<Modifier>(Modifier{{9,-2,0}});
    auto extra = std::make_shared<Modifier>(Modifier{{1,0,0}});
    map.set(1315,first);
    patch.set(1315,next);
    patch.set(178,extra);
    require(map.get(1315,extra)==first && map.get(1315,42)==42 && map.get(178,42)==42,
            "typed lookup and defaults");
    map.merge_properties(patch,true);
    require(map.size()==1 && map.get(1315,extra)==first,"keep current, omit absent");
    map.merge_properties(patch,false);
    require(map.size()==1 && map.get(1315,extra)==next,"replace current, omit absent");
    map.set(1315,first);
    map.set_properties(patch);
    require(map.size()==2 && map.get(178,first)==extra,"set shares modifiers");
    require(map.to_portable_db_string(defs)=="1315_8_9_-2_0|178_8_1_0_0","portable triples");
    map.remove(178);
    map.remove(178);
    require(map.size()==1 && map.get(178,first)==first,"remove is idempotent");
    require(map.to_string(defs)=="[bonus (1315) - KMagicAttrib] = {9, -2, 0}, ","trailing delimiter");
    map.set(999,12);
    map.set_properties(patch);
    require(map.to_portable_db_string(defs)=="1315_8_9_-2_0|178_8_1_0_0","skip missing definitions");
    map.remove(1315);
    map.set(1315,first);
    require(map.to_portable_db_string(defs)=="1315_8_2_3_4|178_8_1_0_0","reuse slot");
    require(map.to_string({})=="" && map.to_portable_db_string({})=="","empty output");

    const PropertyValue samples[]{std::uint8_t{255},std::int16_t{-7},1234,std::int64_t{3000000000},
                                  1.5f,-2.75,std::string("sample")};
    const std::string expected[]{"255","-7","1234","3000000000","1.5","-2.75","sample"};
    const std::string labels[]{"Byte","Short","Int32","Int64","Float","Double","String"};
    for (int i=0;i<7;++i) {
        PropertyDictionary row;
        const auto id = static_cast<std::int16_t>(i-30000);
        defs[id] = {"test",static_cast<PropertyType>(i+1)};
        row.set(id,samples[i]);
        require(row.to_portable_db_string(defs)==std::to_string(id)+"_"+std::to_string(i+1)+"_"+expected[i]+"_0_0",
                "scalar portable value");
        if (i==6) require(!row.to_string(defs),"string diagnostic cast fails");
        else require(row.to_string(defs)=="[test ("+std::to_string(id)+") - "+labels[i]+"] = "+expected[i]+", ",
                     "scalar diagnostic");
    }
    PropertyDictionary numbers;
    for (auto [n,expected_text] : {std::pair{1e-5,"1E-05"},{-0.0001,"-0.0001"},{-0.0,"-0"},
                                   {1e16,"10000000000000000"},{1e17,"1E+17"}}) {
        numbers.set(-29995,n);
        require(numbers.to_portable_db_string(defs)==std::string("-29995_6_")+expected_text+"_0_0",
                "invariant precision");
    }
    numbers.set(-29994,1.5);
    require(numbers.to_string(defs)->ends_with("[test (-29994) - String] = 1.5, "),"diagnostic unboxes double");
    require(!numbers.to_portable_db_string(defs),"portable text expects string");
    numbers.remove(-29994);
    numbers.set(-29995,7);
    require(!numbers.to_portable_db_string(defs),"invalid portable cast");
}
