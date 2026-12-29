/*
 * Copyright 2027 rainy-juzixiao
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include <catch2/catch_all.hpp>
#include <rettr/rettr.hpp>
#include <cstdint>
#include <new>
#include <string>
#include <type_traits>

namespace {
    struct constructor_test_point {
        constructor_test_point(int x, int y) : x(x), y(y) {
        }

        int x;
        int y;
    };

    rettr_fn make_constructor_test_point(std::string key) -> constructor_test_point {
        return {static_cast<int>(key.size()), -1};
    }

    struct destructor_test_value {
        explicit destructor_test_value(int *counter = nullptr) noexcept : counter(counter) {
        }

        ~destructor_test_value() {
            if (counter) {
                ++*counter;
            }
        }

        int *counter;
    };

    struct enum_test_container {
        enum class state : std::int16_t {
            negative = -7,
            zero = 0,
            positive = 42,
            alias = 42
        };
    };

    enum class enum_test_automatic {
        negative = -2,
        zero = 0,
        positive = 8
    };
}

RETTR_REGISTRATION {
    using namespace rettr;

    registration::class_<constructor_test_point>("constructor_test_point")
        .constructor<int, int>()(parameter_names("x", "y"), default_arguments(7), metadata("kind", "pair"))
        .constructor(&make_constructor_test_point)(parameter_names("key"), metadata("kind", "factory"))
        .property("x", &constructor_test_point::x)
        .property("y", &constructor_test_point::y, registration::private_access);

    registration::class_<destructor_test_value>("destructor_test_value")
        .constructor<>();

    registration::class_<enum_test_container>("enum_test_container")
        .enumeration<enum_test_container::state>("state")(
            value("negative", enum_test_container::state::negative),
            value("zero", enum_test_container::state::zero),
            value("positive", enum_test_container::state::positive),
            value("alias", enum_test_container::state::alias),
            metadata("domain", "manual"));

    registration::enumeration<enum_test_automatic>("enum_test_automatic");
}

TEST_CASE("constructor - overloads, default arguments and metadata", "[constructor]") {
    using namespace rettr;

    const auto registered = type::from_name("constructor_test_point");
    REQUIRE(registered);
    REQUIRE(registered.constructors().size() == 2);

    const auto pair = registered.constructor({rettr_typeid(int), rettr_typeid(int)});
    REQUIRE(pair);
    CHECK(pair.declaring_type() == registered);
    CHECK(pair.return_type() == rettr_typeid(constructor_test_point));
    CHECK(pair.parameter_count() == 2);
    CHECK(pair.access_level() == access_levels::public_access);

    const auto first = pair.parameter(0);
    const auto second = pair.parameter(1);
    REQUIRE(first);
    REQUIRE(second);
    CHECK(first.name() == "x");
    CHECK(first.index() == 0);
    CHECK(first.type() == type::from<int>());
    CHECK_FALSE(first.has_default_value());
    CHECK(second.name() == "y");
    CHECK(second.index() == 1);
    REQUIRE(second.has_default_value());
    CHECK(second.default_value().as<int>() == 7);
    CHECK_FALSE(pair.parameter(2));

    REQUIRE(pair.metadata("kind").value().is<std::string>());
    CHECK(pair.metadata("kind").value().as<std::string>() == "pair");
    CHECK_FALSE(pair.metadata("missing").value().has_value());
    CHECK(pair.metadatas().size() == 1);

    auto created = pair.construct(3, 4);
    REQUIRE(created.is<constructor_test_point>());
    CHECK(created.as<constructor_test_point>().x == 3);
    CHECK(created.as<constructor_test_point>().y == 4);

    auto defaults = pair.construct(5);
    REQUIRE(defaults.is<constructor_test_point>());
    CHECK(defaults.as<constructor_test_point>().x == 5);
    CHECK(defaults.as<constructor_test_point>().y == 7);

    auto variadic = pair.construct_variadic({8, 9});
    REQUIRE(variadic.is<constructor_test_point>());
    CHECK(variadic.as<constructor_test_point>().x == 8);
    CHECK(variadic.as<constructor_test_point>().y == 9);
    REQUIRE_THROWS_AS(pair.construct(), argument_count_mismatch);

    const auto factory = registered.constructor({rettr_typeid(std::string)});
    REQUIRE(factory);
    CHECK(factory.declaring_type() == registered);
    CHECK(factory.parameter(0).name() == "key");
    CHECK(factory.metadata("kind").value().as<std::string>() == "factory");
    auto via_factory = registered.create(std::string("abc"));
    REQUIRE(via_factory.is<constructor_test_point>());
    CHECK(via_factory.as<constructor_test_point>().x == 3);
    CHECK(via_factory.as<constructor_test_point>().y == -1);

    CHECK_FALSE(registered.constructor({rettr_typeid(void *)}));
    CHECK_FALSE(constructor{}.declaring_type());
}

TEST_CASE("destructor - manual lifetime and invalid views", "[destructor]") {
    using namespace rettr;
    using storage_type = std::aligned_storage_t<sizeof(destructor_test_value), alignof(destructor_test_value)>;

    const auto registered = type::from_name("destructor_test_value");
    const auto dtor = registered.destructor();
    REQUIRE(dtor);
    CHECK_FALSE(dtor.empty());
    CHECK(dtor.declaring_type() == registered);
    CHECK(dtor.destructed_type() == registered);
    CHECK(dtor == registered.destructor());

    const destructor missing;
    CHECK(missing.empty());
    CHECK_FALSE(missing);
    CHECK_FALSE(missing.declaring_type());
    CHECK_FALSE(missing.invoke(object_view{}));
    CHECK_FALSE(dtor.invoke(object_view{}));
    CHECK_FALSE(registered.destroy(object_view{}));

    int unrelated = 0;
    CHECK_FALSE(dtor.invoke(object_view{unrelated}));
    CHECK_FALSE(registered.destroy(object_view{unrelated}));
    CHECK_FALSE(type{}.destroy(object_view{unrelated}));

    destructor_test_value *null_pointer = nullptr;
    CHECK_FALSE(dtor.invoke(object_view{null_pointer}));

    int count = 0;
    storage_type first_storage;
    auto *first = ::new (&first_storage) destructor_test_value(&count);
    REQUIRE(registered.destroy(object_view{*first}));
    CHECK(count == 1);

    storage_type second_storage;
    auto *second = ::new (&second_storage) destructor_test_value(&count);
    REQUIRE(dtor.invoke(object_view{second}));
    CHECK(count == 2);

    storage_type reference_storage;
    auto *reference_value = ::new (&reference_storage) destructor_test_value(&count);
    any::reference reference{*reference_value};
    REQUIRE(dtor.invoke(as_object_view(reference)));
    CHECK(count == 3);
}

TEST_CASE("destructor - owning views are never manually destroyed", "[destructor]") {
    using namespace rettr;

    const auto registered = type::from_name("destructor_test_value");
    REQUIRE(registered.destructor());

    int count = 0;
    {
        any value{std::in_place_type<destructor_test_value>, &count};
        auto view = as_object_view(value);
        object_view copy = view;
        object_view moved = std::move(copy);

        CHECK_FALSE(registered.destroy(view));
        CHECK_FALSE(registered.destroy(moved));

        object_view assigned;
        assigned = view;
        CHECK_FALSE(registered.destroy(assigned));
        CHECK(value.has_value());
        CHECK(count == 0);
    }
    CHECK(count == 1);

    auto unique = registered.create_object();
    auto shared = registered.create_shared();
    REQUIRE(unique.has_value());
    REQUIRE(shared.has_value());
    const object_view unique_view = unique;
    const object_view shared_view = shared;
    CHECK(unique_view.type() == rettr_typeid(destructor_test_value));
    CHECK(shared_view.type() == rettr_typeid(destructor_test_value));
    CHECK_FALSE(registered.destroy(unique_view));
    CHECK_FALSE(registered.destroy(shared_view));
    CHECK(unique.has_value());
    CHECK(shared.has_value());
}

TEST_CASE("enumeration - explicit names, aliases, metadata and underlying type", "[enumeration]") {
    using namespace rettr;
    using state = enum_test_container::state;

    const auto reflected_type = type::from<state>();
    REQUIRE(reflected_type.is_enumeration());
    const auto reflected = reflected_type.enumeration();
    REQUIRE(reflected);
    CHECK(reflected.name() == "state");
    CHECK(reflected.type() == reflected_type);

    const auto underlying = reflected.underlying_type();
    REQUIRE(underlying);
    CHECK(underlying == type::from<std::int16_t>());
    CHECK(reflected.declaring_type() == type::from<enum_test_container>());

    REQUIRE(reflected.names().size() == 4);
    REQUIRE(reflected.values().size() == 4);
    CHECK(reflected.names()[0] == "negative");
    CHECK(reflected.values()[0].as<state>() == state::negative);
    CHECK(reflected.names()[3] == "alias");
    CHECK(reflected.name_to_value("alias").as<state>() == state::positive);
    CHECK(reflected.value_to_name(state::positive) == "positive");
    CHECK_FALSE(reflected.name_to_value("missing").has_value());
    CHECK(reflected.value_to_name(static_cast<state>(99)).empty());

    REQUIRE(reflected.metadata("domain").value().is<std::string>());
    CHECK(reflected.metadata("domain").value().as<std::string>() == "manual");
    CHECK(reflected.metadatas().size() == 1);
    CHECK(reflected_type.metadata("domain").as<std::string>() == "manual");
    CHECK_FALSE(reflected.metadata("missing").value().has_value());
}

TEST_CASE("enumeration - automatic sparse entries and empty descriptor", "[enumeration]") {
    using namespace rettr;
    using state = enum_test_automatic;

    const auto reflected = type::from<state>().enumeration();
    REQUIRE(reflected);
    REQUIRE(reflected.names().size() == 3);
    REQUIRE(reflected.values().size() == 3);
    CHECK(reflected.name_to_value("negative").as<state>() == state::negative);
    CHECK(reflected.name_to_value("zero").as<state>() == state::zero);
    CHECK(reflected.name_to_value("positive").as<state>() == state::positive);
    CHECK(reflected.value_to_name(state::negative) == "negative");
    CHECK_FALSE(reflected.declaring_type());

    const enumeration missing;
    CHECK_FALSE(missing);
    CHECK(missing.name().empty());
    CHECK(missing.names().empty());
    CHECK(missing.values().empty());
    CHECK(missing.metadatas().empty());
    CHECK_FALSE(missing.type());
    CHECK_FALSE(missing.underlying_type());
    CHECK_FALSE(missing.declaring_type());
    CHECK_FALSE(missing.name_to_value("missing").has_value());
    CHECK(missing.value_to_name(state::negative).empty());
}

TEST_CASE("object - property filters preserve requested access", "[object][property]") {
    using namespace rettr;

    const auto registered = type::from_name("constructor_test_point");
    auto unique = registered.create_object(1, 2);
    auto shared = registered.create_shared(3, 4);
    REQUIRE(unique.has_value());
    REQUIRE(shared.has_value());

    const auto non_public = filter_item::instance_item | filter_item::non_public_access;

    const auto unique_properties = unique.properties(non_public);
    const auto shared_properties = shared.properties(non_public);
    REQUIRE(unique_properties.size() == 1);
    REQUIRE(shared_properties.size() == 1);
    CHECK(unique_properties.begin()->name() == "y");
    CHECK(shared_properties.begin()->name() == "y");

    const auto public_properties = unique.properties(filter_item::instance_item | filter_item::public_access);
    REQUIRE(public_properties.size() == 1);
    CHECK(public_properties.begin()->name() == "x");
}
