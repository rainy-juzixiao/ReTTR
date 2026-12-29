#if RETTR_HAS_CXX26_STATIC_REFLECTION

#include <rettr/registration>
#include <iostream>

struct MyBase {
    int hello() {
        return 0;
    }
};

struct MyBase1 {
    int hello() {
        return 0;
    }
};

struct MyStruct : public MyBase, private MyBase1 {
    enum class enum1 {
        a,
        b,
        c
    };

    enum class enum2 {
        one,
        two,
        three
    };

    struct t {
        void func(double) {
        };
    };

    MyStruct() {
    };

    explicit MyStruct(int data) : data(data) {
    }

    [[= rettr::annotations::mark_as_constructor_func]]
    static MyStruct create_my_structure(std::string) {
        return {};
    }

    [[= rettr::annotations::metadata<"TEN", 10>()]]
    void func(double v) {
        std::cout << "Func called with v = " << v << '\n';
    };

    [[=rettr::annotations::metadata<"DATA", "Here Is Data">()]]
    int data;
};

RETTR_REGISTRATION {
    using namespace rettr;
    registration::class_<MyStruct>("MyStruct")
            .make_this_available()
            .make_bases_available()
            .make_bases_available(registration::private_access);
}

void visit(rettr::type t) {
    if (t.is_enumeration()) {
        std::cout << "type: " << t.name() << '\n';

        for (const auto &enumerator_name: t.enumeration().names()) {
            std::cout << "enumerator: " << enumerator_name << '\n';
        }
    } else {
        std::cout << "type: " << t.name() << '\n';
        for (const auto &constructor: t.constructors()) {
            std::cout << "ctor: \n";
            std::cout << '\t';
            if (constructor.parameter_count() == 0) {
                std::cout << "default constructor\n";
            }
            for (const auto &parameter: constructor.parameter_infos()) {
                std::cout << parameter.name() << ": " << parameter.type().name() << '\n';
            }
        }

        for (const auto &m: t.methods()) {
            std::cout << "method: " << m.name() << " -> " << rettr::type::from_typeid(m.return_type()).name() << '\n';
            for (const auto &param: m.parameter_infos()) {
                std::cout << "\tparam " << param.index() << ": " << param.type().name() << " " << param.name() << '\n';
            }
            for (const auto &metadata: m.metadatas()) {
                std::cout << "\tmetadata " << metadata.key() << " -> " << metadata.value() << '\n';
            }
        }

        for (const auto &prop: t.properties()) {
            std::cout << "property: " << prop.name() << " : " << rettr::type::from_typeid(prop.property_type()).name() << '\n';
            for (const auto &metadata: prop.metadatas()) {
                std::cout << "\tmetadata " << metadata.key() << " -> " << metadata.value() << '\n';
            }
        }

        for (const auto &base: t.base_classes()) {
            std::cout << "base: " << base.name() << '\n';
        }

        for (const auto &derived: t.derived_classes()) {
            std::cout << "derived: " << derived.name() << '\n';
        }
    }
    std::cout << '\n';
}

int main() {
    visit(rettr::type::from<MyStruct>());
    visit(rettr::type::from<MyStruct::enum1>());
    visit(rettr::type::from<MyStruct::enum2>());
    visit(rettr::type::from<MyStruct::t>());
    return 0;
}

#else

int main() {}

#endif