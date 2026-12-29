/*
 * Copyright 2026 rainy-juzixiao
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
#ifndef RETTR_DESTRUCTOR_HPP
#define RETTR_DESTRUCTOR_HPP

#include <rettr/object_view.hpp>

namespace rettr::implements {
    struct destructor_vtable {
        bool (*invoke)(void *ptr, bool is_pointer) noexcept;

        const class typeinfo &(*destructed_type)() noexcept;

        bool (*is_valid)(const class typeinfo &) noexcept;
    };

    template <typename Ty>
    struct destructor_vtable_impl {
        static rettr_fn invoke(void *ptr, bool is_pointer) noexcept -> bool {
            if (!ptr) {
                return false;
            }

            auto *target = is_pointer ? *static_cast<Ty *const *>(ptr) : static_cast<Ty *>(ptr);
            if (!target) {
                return false;
            }

            try {
                target->~Ty();
                return true;
            } catch (...) {
                return false;
            }
        }

        static const class typeinfo &destructed_type() noexcept {
            return typeinfo::of<Ty>();
        }

        static rettr_fn is_valid(const class typeinfo &t) noexcept -> bool {
            if (t.has_traits(traits::is_volatile) || (!t.is_pointer() && t.has_traits(traits::is_const))) {
                return false;
            }

            const auto normalized = t.remove_reference().remove_cv();
            return normalized == typeinfo::create<Ty>() || normalized == typeinfo::create<Ty *>();
        }

        static constexpr destructor_vtable vtable{&invoke, &destructed_type, &is_valid};
    };
}

namespace rettr {
    class RETTR_API destructor {
    public:
        destructor() noexcept = default;

        template <typename Ty>
        static destructor make() noexcept {
            return destructor{&implements::destructor_vtable_impl<Ty>::vtable};
        }

        // Only manually managed object lifetimes may be ended through this interface.
        // Views of objects held by an owning any/object/shared_object are rejected.
        rettr_fn invoke(object_view obj) const noexcept -> bool {
            if (empty() || !obj.valid() || obj.lifetime_managed_ || !vtable_->is_valid(obj.type())) {
                return false;
            }

            return vtable_->invoke(obj.target_as_void_ptr(), obj.type().is_pointer());
        }

        rettr::type declaring_type() const noexcept;

        rettr::type destructed_type() const noexcept;

        bool empty() const noexcept {
            return vtable_ == nullptr;
        }

        explicit operator bool() const noexcept {
            return !empty();
        }

        bool operator==(const destructor &right) const noexcept {
            return vtable_ == right.vtable_;
        }

        bool operator!=(const destructor &right) const noexcept {
            return vtable_ != right.vtable_;
        }

    private:
        explicit destructor(const implements::destructor_vtable *vtable) noexcept : vtable_(vtable) {
        }

        const implements::destructor_vtable *vtable_{nullptr};
    };
}

#endif
