cmake_minimum_required(VERSION 3.16)
project(ktmcore LANGUAGES CXX)

add_library(ktmcore STATIC
    src/gameplay/coordinates.cpp
    src/gameplay/graph.cpp
    src/gameplay/route.cpp
    src/gameplay/character_travel.cpp
    src/gameplay/geometry.cpp
    src/gameplay/motion.cpp
    src/gameplay/portals.cpp
    src/gameplay/travel.cpp
    src/protocol/boards.cpp
    src/protocol/commerce.cpp
    src/protocol/group_name.cpp
    src/protocol/orders.cpp
    src/protocol/trade.cpp
    src/serialization/layouts.cpp
    src/session/conversion.cpp
    src/gameplay/combat_run.cpp
    src/gameplay/combat_state.cpp
    src/gameplay/consumables.cpp
    src/gameplay/effects.cpp
    src/gameplay/feedback.cpp
    src/gameplay/spells.cpp
    src/network/services.cpp
    src/protocol/family.cpp
    src/protocol/guild.cpp
    src/protocol/welfare_tabs.cpp
    src/session/access.cpp
    src/session/flow.cpp
    src/session/recovery.cpp
    src/session/roles.cpp
    src/session/servers.cpp
    src/gameplay/bag.cpp
    src/gameplay/interactions.cpp
    src/gameplay/pickup.cpp
    src/gameplay/quest_trace.cpp
    src/gameplay/skill_tree.cpp
    src/gameplay/targeting.cpp
    src/gameplay/tasks.cpp
    src/gameplay/tracker.cpp
    src/session/lifecycle.cpp
    src/state/abilities.cpp
    src/state/camp.cpp
    src/state/crowd.cpp
    src/state/headers.cpp
    src/state/inventory.cpp
    src/state/population.cpp
    src/state/relations.cpp
    src/state/scene.cpp
    src/state/scene_objects.cpp
    src/state/updates.cpp
    src/gameplay/buffs.cpp
    src/gameplay/skill_text.cpp
    src/session/pulse.cpp
    src/session/transition.cpp
    src/session/world.cpp
    src/state/goods.cpp
    src/gameplay/calendar.cpp
    src/gameplay/commerce.cpp
    src/gameplay/conversions.cpp
    src/gameplay/inspection.cpp
    src/gameplay/merchant.cpp
    src/gameplay/rating.cpp
    src/session/batch.cpp
    src/session/remote.cpp
    src/session/social_frames.cpp
    src/ktmcore.cpp
    src/network/channel.cpp
    src/serialization/legacy.cpp
    src/session/ingest.cpp
    src/state/storage.cpp
    src/network/connection.cpp
    src/network/websocket.cpp
    src/network/timing.cpp
    src/network/requests.cpp
    src/protocol/dispatch.cpp
    src/protocol/activity.cpp
    src/protocol/welfare.cpp
    src/protocol/dialog.cpp
    src/protocol/mail.cpp
    src/protocol/social.cpp
    src/protocol/team.cpp
    src/protocol/combat.cpp
    src/protocol/inventory.cpp
    src/protocol/storage.cpp
    src/protocol/forge.cpp
    src/serialization/framing.cpp
    src/serialization/protobuf.cpp
    src/serialization/message.cpp
    src/serialization/envelope.cpp
)
add_library(ktmcore::ktmcore ALIAS ktmcore)

target_compile_features(ktmcore PUBLIC cxx_std_20)
target_include_directories(ktmcore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
set_target_properties(ktmcore PROPERTIES
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    include(CTest)
    if(BUILD_TESTING)
        function(ktmcore_test name)
            add_executable(ktmcore_${name}_test tests/${name}.cpp)
            target_link_libraries(ktmcore_${name}_test PRIVATE ktmcore::ktmcore)
            add_test(NAME ${name} COMMAND ktmcore_${name}_test)
        endfunction()
        function(ktmcore_gameplay_test name)
            add_executable(ktmcore_gameplay_${name}_test tests/gameplay/${name}.cpp)
            target_link_libraries(ktmcore_gameplay_${name}_test PRIVATE ktmcore::ktmcore)
            add_test(NAME gameplay_${name} COMMAND ktmcore_gameplay_${name}_test)
        endfunction()
        ktmcore_gameplay_test(character_travel)
        ktmcore_gameplay_test(geometry)
        ktmcore_gameplay_test(motion)
        ktmcore_gameplay_test(portals)
        ktmcore_gameplay_test(travel)
        ktmcore_gameplay_test(combat_run)
        ktmcore_gameplay_test(combat_state)
        ktmcore_gameplay_test(consumables)
        ktmcore_gameplay_test(effects)
        ktmcore_gameplay_test(feedback)
        ktmcore_gameplay_test(spells)
        ktmcore_gameplay_test(bag)
        ktmcore_gameplay_test(interactions)
        ktmcore_gameplay_test(pickup)
        ktmcore_gameplay_test(quest_trace)
        ktmcore_gameplay_test(skill_support)
        ktmcore_gameplay_test(skill_tree)
        ktmcore_gameplay_test(targeting)
        ktmcore_gameplay_test(tasks)
        ktmcore_gameplay_test(tracker)
        ktmcore_gameplay_test(buffs)
        ktmcore_gameplay_test(skill_text)
        ktmcore_gameplay_test(calendar)
        ktmcore_gameplay_test(commerce)
        ktmcore_gameplay_test(conversions)
        ktmcore_gameplay_test(inspection)
        ktmcore_gameplay_test(merchant)
        ktmcore_gameplay_test(rating)
        ktmcore_gameplay_test(coordinates)
        ktmcore_gameplay_test(graph)
        ktmcore_gameplay_test(route)
        ktmcore_test(commerce)
        ktmcore_test(layouts)
        ktmcore_test(orders)
        ktmcore_test(trade)
        ktmcore_test(word)
        ktmcore_test(access)
        ktmcore_test(family)
        ktmcore_test(flow)
        ktmcore_test(guild)
        ktmcore_test(recovery)
        ktmcore_test(roles)
        ktmcore_test(servers)
        ktmcore_test(services)
        ktmcore_test(welfare_tabs)
        ktmcore_test(abilities)
        ktmcore_test(camp)
        ktmcore_test(crowd)
        ktmcore_test(headers)
        ktmcore_test(inventory_state)
        ktmcore_test(lifecycle)
        ktmcore_test(population)
        ktmcore_test(relations)
        ktmcore_test(scene)
        ktmcore_test(scene_objects)
        ktmcore_test(updates)
        ktmcore_test(goods)
        ktmcore_test(links)
        ktmcore_test(pulse)
        ktmcore_test(transition)
        ktmcore_test(world)
        ktmcore_test(batch)
        ktmcore_test(native_link)
        ktmcore_test(remote)
        ktmcore_test(social_frames)
        ktmcore_test(api_version)
        ktmcore_test(channel)
        ktmcore_test(codes)
        ktmcore_test(ingest)
        ktmcore_test(legacy)
        ktmcore_test(storage)
        ktmcore_test(framing)
        ktmcore_test(protobuf)
        ktmcore_test(message)
        ktmcore_test(envelope)
        ktmcore_test(dispatch)
        ktmcore_test(connection)
        ktmcore_test(websocket)
        ktmcore_test(timing)
        ktmcore_test(requests)
        ktmcore_test(activity)
        ktmcore_test(combat)
        ktmcore_test(inventory)
        ktmcore_test(dialog)
        ktmcore_test(mail)
        ktmcore_test(social)
    endif()
endif()
