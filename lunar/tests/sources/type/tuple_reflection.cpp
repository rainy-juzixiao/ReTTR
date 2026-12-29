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
#include <rettr/moon/tuple_like.hpp>

namespace rettr_tuple_tests {
    struct manual_tuple {
        int number;
        double ratio;
    };

#if RETTR_HAS_CXX26 && RETTR_HAS_CXX26_STATIC_REFLECTION
    struct native_tuple {
        [[= rettr::annotations::moon::rename("first")]]
        int number;
        [[= rettr::annotations::moon::ignore]]
        bool hidden;
        double ratio;
    };
#endif
}

RETTR_REFLECT_TUPLE_LIKE(rettr_tuple_tests::manual_tuple, number, ratio)

TEST_CASE("tuple reflection - manual member binding and names", "[tuple-reflection]") {
    using rettr_tuple_tests::manual_tuple;

    constexpr auto names = rettr::get_member_names<manual_tuple>();
    CHECK(rettr::member_count_v<manual_tuple> == 2);
    CHECK(names[0] == "number");
    CHECK(names[1] == "ratio");

    manual_tuple object{5, 2.0};
    auto members = rettr::struct_bind_tuple(object);
    *std::get<0>(members) = 9;
    CHECK(object.number == 9);
    CHECK(rettr::get<1>(object) == 2.0);
}

#if RETTR_HAS_CXX26 && RETTR_HAS_CXX26_STATIC_REFLECTION
TEST_CASE("tuple reflection - native names, ignore and member binding", "[native-reflection][tuple-reflection]") {
    using rettr_tuple_tests::native_tuple;

    constexpr auto names = rettr::get_member_names<native_tuple>();
    static_assert(rettr::member_count_v<native_tuple> == 2);
    CHECK(names[0] == "first");
    CHECK(names[1] == "ratio");

    native_tuple object{5, true, 2.0};
    auto members = rettr::struct_bind_tuple(object);
    static_assert(std::tuple_size_v<decltype(members)> == 2);
    *std::get<0>(members) = 9;
    CHECK(object.number == 9);
    CHECK(object.hidden);
    CHECK(rettr::get<1>(object) == 2.0);
}
#endif
