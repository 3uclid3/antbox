#pragma once

#include <utility>

#include <ant/change_accumulator.hpp>
#include <ant/changeset.hpp>
#include <ant/database.hpp>
#include <ant/env.hpp>
#include <ant/inspector.hpp>

namespace antbox {

struct system_fixture
{
    explicit system_fixture(ant::schema&& schema);

    template<typename T>
    auto get_env() -> T&;

    template<typename... T>
    auto set_env(T... values) -> void;

    template<typename... T>
    auto create_entity(T... values) -> ant::entity;

    ant::database db;
};

inline system_fixture::system_fixture(ant::schema&& schema) : db(std::move(schema)) {}

template<typename T>
auto system_fixture::get_env() -> T&
{
    return db.execute([](ant::env_of<T> env) -> T& { return env.template get<T>(); });
}

template<typename... T>
auto system_fixture::set_env(T... values) -> void
{
    ant::change_accumulator changes{db.schema()};
    db.execute([&](ant::changeset_of<ant::set_env<T...>> cs) {
        (cs.template set_env<T>(std::move(values)), ...);
    },
               changes);
    db.flush(std::span{&changes, 1});
}

template<typename... T>
auto system_fixture::create_entity(T... values) -> ant::entity
{
    ant::change_accumulator changes{db.schema()};
    const auto entity = db.execute([&](ant::changeset_of<ant::create, ant::attach<T...>> cs) {
        const auto e = cs.create();
        (cs.template attach<T>(e, std::move(values)), ...);
        return e;
    },
                                   changes);
    db.flush(std::span{&changes, 1});
    return entity;
}

} // namespace antbox
