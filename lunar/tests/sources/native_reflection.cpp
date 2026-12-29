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
#include <rettr/core/prerequisites.hpp>

#if RETTR_HAS_CXX26 && RETTR_HAS_CXX26_STATIC_REFLECTION

#include <catch2/catch_all.hpp>
#include <rettr/moon/enumeration.hpp>
#include <rettr/rettr.hpp>

namespace rettr_native_tests {
    struct constructor_only {
        explicit constructor_only(int initial) : value(initial) {
        }

        int value;
    };

    struct constructor_overloads {
        [[= rettr::annotations::metadata<"kind", 1>()]]
        constructor_overloads(int first, double second) : value(first + static_cast<int>(second)) {
        }

        [[= rettr::annotations::metadata<"kind", 2>()]]
        constructor_overloads(double left, int right) : value(static_cast<int>(left) - right) {
        }

        int value;
    };

    struct factory_product {
        explicit factory_product(int value) : value(value) {
        }

        [[= rettr::annotations::mark_as_constructor_func]]
        [[= rettr::annotations::metadata<"kind", 3>()]]
        static rettr_fn make(double amount) -> factory_product {
            return factory_product(static_cast<int>(amount) * 2);
        }

        static rettr_fn ordinary(bool enabled) -> factory_product {
            return factory_product(enabled ? 1 : 0);
        }

        int value;
    };

    struct native_members {
        [[= rettr::annotations::metadata<"tag", 7>()]]
        int value{5};

        [[= rettr::annotations::metadata<"tag", 11>()]]
        rettr_fn add(int delta) -> int {
            value += delta;
            return value;
        }

        [[= rettr::annotations::metadata<"tag", 12>()]]
        rettr_fn subtract(int amount) -> int {
            value -= amount;
            return value;
        }
    };

    struct mixed_members {
        int visible{7};
        unsigned flags : 2;

    protected:
        int protected_value{8};

    private:
        int private_value{9};
    };

    enum class annotated_enum {
        first [[= rettr::annotations::moon::rename("first_name")]] = 10,
        alias [[= rettr::annotations::moon::rename("alias_name")]] = 10,
        hidden [[= rettr::annotations::moon::ignore]] = 30,
        last = 400
    };
}

TEST_CASE("native registration - constructor-only scanning", "[native-reflection]") {
    using namespace rettr;
    using rettr_native_tests::constructor_only;

    registration::class_<constructor_only>("native_constructor_only").make_constructor_available();

    auto reflected = type::from<constructor_only>();
    auto ctor = reflected.constructor({typeinfo::of<int>()});
    REQUIRE_FALSE(ctor.empty());
    CHECK(ctor.parameter(0).name() == "initial");
    CHECK(reflected.property("value").empty());

    auto result = ctor.construct(23);
    REQUIRE(result.has_value());
    CHECK(result.as<constructor_only>().value == 23);
}

TEST_CASE("native registration - constructor metadata follows ordered parameter types", "[native-reflection]") {
    using namespace rettr;
    using rettr_native_tests::constructor_overloads;

    registration::class_<constructor_overloads>("native_constructor_overloads")
        .constructor<int, double>()
        .constructor<double, int>();

    auto reflected = type::from<constructor_overloads>();
    auto first = reflected.constructor({typeinfo::of<int>(), typeinfo::of<double>()});
    auto second = reflected.constructor({typeinfo::of<double>(), typeinfo::of<int>()});
    REQUIRE_FALSE(first.empty());
    REQUIRE_FALSE(second.empty());

    CHECK(first.parameter(0).name() == "first");
    CHECK(first.parameter(1).name() == "second");
    CHECK(first.metadata(std::string_view{"kind"}).value() == 1);
    CHECK(second.parameter(0).name() == "left");
    CHECK(second.parameter(1).name() == "right");
    CHECK(second.metadata(std::string_view{"kind"}).value() == 2);

    CHECK(first.construct(7, 3.0).as<constructor_overloads>().value == 10);
    CHECK(second.construct(7.0, 3).as<constructor_overloads>().value == 4);
}

TEST_CASE("native registration - annotated static factory only", "[native-reflection]") {
    using namespace rettr;
    using rettr_native_tests::factory_product;

    registration::class_<factory_product>("native_factory_product").make_constructor_available();

    auto reflected = type::from<factory_product>();
    auto factory = reflected.constructor({typeinfo::of<double>()});
    REQUIRE_FALSE(factory.empty());
    CHECK(factory.parameter(0).name() == "amount");
    CHECK(factory.metadata(std::string_view{"kind"}).value() == 3);
    CHECK(factory.construct(8.0).as<factory_product>().value == 16);
    CHECK(reflected.constructor({typeinfo::of<bool>()}).empty());
}

TEST_CASE("native registration - property and method scanning preserves entity metadata", "[native-reflection]") {
    using namespace rettr;
    using rettr_native_tests::native_members;

    registration::class_<native_members>("native_members")
        .make_member_data_available()
        .make_member_functions_available();

    auto reflected = type::from<native_members>();
    auto property = reflected.property("value");
    auto add = reflected.method("add");
    auto subtract = reflected.method("subtract");
    REQUIRE_FALSE(property.empty());
    REQUIRE_FALSE(add.empty());
    REQUIRE_FALSE(subtract.empty());

    CHECK(property.metadata(std::string_view{"tag"}).value() == 7);
    CHECK(add.metadata(std::string_view{"tag"}) == 11);
    CHECK(subtract.metadata(std::string_view{"tag"}) == 12);
    CHECK(add.parameter_infos()[0].name() == "delta");
    CHECK(subtract.parameter_infos()[0].name() == "amount");

    native_members obj;
    CHECK(add.invoke(obj, 4).as<int>() == 9);
    CHECK(subtract.invoke(obj, 2).as<int>() == 7);
    CHECK(property.value(obj).construct_from_this().as<int>() == 7);
    property.value(obj, 15);
    CHECK(obj.value == 15);
}

TEST_CASE("native registration - only addressable accessible data members are scanned", "[native-reflection]") {
    using namespace rettr;
    using rettr_native_tests::mixed_members;

    registration::class_<mixed_members>("native_mixed_members").make_member_data_available();

    auto reflected = type::from<mixed_members>();
    auto visible = reflected.property("visible");
    mixed_members object;
    REQUIRE_FALSE(visible.empty());
    CHECK(visible.value(object).construct_from_this().as<int>() == 7);
    CHECK(reflected.property("flags").empty());
    CHECK(reflected.property("protected_value").empty());
    CHECK(reflected.property("private_value").empty());
}

TEST_CASE("native enum reflection - aliases retain their own annotation", "[native-reflection]") {
    using namespace rettr;
    using rettr_native_tests::annotated_enum;

    constexpr auto names = enum_names<annotated_enum>();
    REQUIRE(names.size() == 3);
    CHECK(names[0] == "first_name");
    CHECK(names[1] == "alias_name");
    CHECK(names[2] == "last");
    CHECK(enum_cast<annotated_enum>("alias_name") == annotated_enum::alias);
    CHECK_FALSE(enum_cast<annotated_enum>("hidden").has_value());
    CHECK(enum_cast<annotated_enum>(400) == annotated_enum::last);
}

#endif
