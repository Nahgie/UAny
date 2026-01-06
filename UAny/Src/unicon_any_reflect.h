#pragma once

#define UANY_DETAIL_CONCAT_INNER(a, b) a##b
#define UANY_DETAIL_CONCAT(a, b) UANY_DETAIL_CONCAT_INNER(a, b)

// uany 리플렉션 등록을 위한 매크로 모음입니다.
#define UANY_ATTR(Name, Value) ::unicon::uany_attribute{ Name, Value }

#define UANY_ATTR_VIEW(Name, ...)                                                           \
    [[maybe_unused]] inline constexpr ::unicon::uany_attribute Name##_storage[] = {         \
        __VA_ARGS__                                                                         \
    };                                                                                      \
    [[maybe_unused]] inline constexpr ::unicon::uany_attribute_view Name =                  \
        ::unicon::detail::attribute_view(Name##_storage)

// 이름 해시를 캐싱해 핫패스 lookup 비용을 줄입니다.
#define UANY_NAME_KEY(Name) ::unicon::name_key(Name)
#define UANY_NAME_KEY_VAR(Var, Name)                                                        \
    [[maybe_unused]] inline constexpr ::unicon::uany_name_key Var = ::unicon::name_key(Name)

// 필드 등록 매크로.
#define UANY_FIELD(Type, Member) ::unicon::field<&Type::Member>()
#define UANY_FIELD_NAMED(Type, Member, Name) ::unicon::field<&Type::Member>(Name)
#define UANY_FIELD_ATTR(Type, Member, Attrs) ::unicon::field<&Type::Member>(#Member, Attrs)
#define UANY_FIELD_NAMED_ATTR(Type, Member, Name, Attrs)                                    \
    ::unicon::field<&Type::Member>(Name, Attrs)

#define UANY_FIELD_OFFSET(Type, Member)                                                     \
    ::unicon::field<&Type::Member>(#Member, offsetof(Type, Member))
#define UANY_FIELD_NAMED_OFFSET(Type, Member, Name)                                         \
    ::unicon::field<&Type::Member>(Name, offsetof(Type, Member))
#define UANY_FIELD_OFFSET_ATTR(Type, Member, Attrs)                                         \
    ::unicon::field<&Type::Member>(#Member, offsetof(Type, Member), Attrs)
#define UANY_FIELD_NAMED_OFFSET_ATTR(Type, Member, Name, Attrs)                             \
    ::unicon::field<&Type::Member>(Name, offsetof(Type, Member), Attrs)

// 멤버 함수 등록 매크로.
#define UANY_METHOD(Type, Method) ::unicon::method<&Type::Method>(#Method)
#define UANY_METHOD_NAMED(Type, Method, Name) ::unicon::method<&Type::Method>(Name)
#define UANY_METHOD_PTR(MemberPtr) ::unicon::method<MemberPtr>()
#define UANY_METHOD_PTR_NAMED(MemberPtr, Name) ::unicon::method<MemberPtr>(Name)
#define UANY_METHOD_ATTR(Type, Method, Attrs) ::unicon::method<&Type::Method>(#Method, Attrs)
#define UANY_METHOD_NAMED_ATTR(Type, Method, Name, Attrs)                                   \
    ::unicon::method<&Type::Method>(Name, Attrs)
#define UANY_METHOD_PTR_ATTR(MemberPtr, Attrs) ::unicon::method<MemberPtr>(Attrs)
#define UANY_METHOD_PTR_NAMED_ATTR(MemberPtr, Name, Attrs)                                  \
    ::unicon::method<MemberPtr>(Name, Attrs)

// 정적 함수 등록 매크로.
#define UANY_STATIC_METHOD(Type, Method) ::unicon::static_method<&Type::Method>(#Method)
#define UANY_STATIC_METHOD_NAMED(Type, Method, Name)                                        \
    ::unicon::static_method<&Type::Method>(Name)
#define UANY_STATIC_METHOD_PTR(Function) ::unicon::static_method<Function>(#Function)
#define UANY_STATIC_METHOD_PTR_NAMED(Function, Name) ::unicon::static_method<Function>(Name)
#define UANY_STATIC_METHOD_ATTR(Type, Method, Attrs)                                        \
    ::unicon::static_method<&Type::Method>(#Method, Attrs)
#define UANY_STATIC_METHOD_NAMED_ATTR(Type, Method, Name, Attrs)                            \
    ::unicon::static_method<&Type::Method>(Name, Attrs)
#define UANY_STATIC_METHOD_PTR_ATTR(Function, Attrs) ::unicon::static_method<Function>(Attrs)
#define UANY_STATIC_METHOD_PTR_NAMED_ATTR(Function, Name, Attrs)                            \
    ::unicon::static_method<Function>(Name, Attrs)

// 생성자 등록 매크로.
#define UANY_CTOR(Type) ::unicon::constructor<Type>()
#define UANY_CTOR_ARGS(Type, ...) ::unicon::constructor<Type, __VA_ARGS__>()
#define UANY_CTOR_ATTR(Type, Attrs) ::unicon::constructor<Type>(Attrs)
#define UANY_CTOR_ARGS_ATTR(Type, Attrs, ...) ::unicon::constructor<Type, __VA_ARGS__>(Attrs)

// 상속 관계 등록 매크로.
#define UANY_BASE(Type, Base) ::unicon::base<Type, Base>()

// 메서드 핸들 조회/캐시 매크로.
#define UANY_FIND_METHOD(Type, Name) ::unicon::find_method_handle<Type>(Name)

// 핫패스에서 재탐색을 피하기 위해 핸들을 캐시합니다.
#define UANY_METHOD_HANDLE(Type, Name)                                                     \
    []() noexcept -> const ::unicon::uany_method* {                                        \
        static const ::unicon::uany_method* handle =                                       \
            ::unicon::find_method_handle<Type>(Name);                                      \
        return handle;                                                                     \
    }()
#define UANY_METHOD_HANDLE_KEY(Type, Key)                                                  \
    []() noexcept -> const ::unicon::uany_method* {                                        \
        static const ::unicon::uany_method* handle =                                       \
            ::unicon::find_method_handle<Type>(Key);                                       \
        return handle;                                                                     \
    }()
#define UANY_METHOD_HANDLE_SIG(Type, Ret, Name, ...)                                       \
    []() noexcept -> const ::unicon::uany_method* {                                        \
        static const ::unicon::uany_method* handle =                                       \
            ::unicon::find_method_handle<Type, Ret, __VA_ARGS__>(Name);                    \
        return handle;                                                                     \
    }()
#define UANY_METHOD_HANDLE_SIG_KEY(Type, Ret, Key, ...)                                    \
    []() noexcept -> const ::unicon::uany_method* {                                        \
        static const ::unicon::uany_method* handle =                                       \
            ::unicon::find_method_handle<Type, Ret, __VA_ARGS__>(Key);                     \
        return handle;                                                                     \
    }()
// 메서드 호출 매크로.
#define UANY_INVOKE(Type, Ret, AnyValue, Name, ...)                                        \
    ::unicon::invoke_method<Type, Ret>(AnyValue, Name, __VA_ARGS__)
#define UANY_INVOKE_HANDLE(Type, Ret, AnyValue, Handle, ...)                               \
    ::unicon::invoke_method_handle<Type, Ret>(AnyValue, Handle, __VA_ARGS__)
#define UANY_INVOKE_HANDLE_UNCHECKED(Type, Ret, AnyValue, Handle, ...)                     \
    ::unicon::invoke_method_handle_unchecked<Type, Ret>(AnyValue, Handle, __VA_ARGS__)
#define UANY_INVOKE_PTR(MemberPtr, AnyValue, ...)                                          \
    ::unicon::invoke_method_ptr<MemberPtr>(AnyValue, __VA_ARGS__)

// 정적 메서드 핸들 조회/캐시 매크로.
#define UANY_FIND_STATIC_METHOD(Type, Name) ::unicon::find_static_method_handle<Type>(Name)
#define UANY_STATIC_METHOD_HANDLE(Type, Name)                                              \
    []() noexcept -> const ::unicon::uany_static_method* {                                 \
        static const ::unicon::uany_static_method* handle =                                \
            ::unicon::find_static_method_handle<Type>(Name);                               \
        return handle;                                                                     \
    }()
#define UANY_STATIC_METHOD_HANDLE_KEY(Type, Key)                                            \
    []() noexcept -> const ::unicon::uany_static_method* {                                  \
        static const ::unicon::uany_static_method* handle =                                 \
            ::unicon::find_static_method_handle<Type>(Key);                                 \
        return handle;                                                                      \
    }()
#define UANY_STATIC_METHOD_HANDLE_SIG(Type, Ret, Name, ...)                                 \
    []() noexcept -> const ::unicon::uany_static_method* {                                  \
        static const ::unicon::uany_static_method* handle =                                 \
            ::unicon::find_static_method_handle<Type, Ret, __VA_ARGS__>(Name);              \
        return handle;                                                                      \
    }()
#define UANY_STATIC_METHOD_HANDLE_SIG_KEY(Type, Ret, Key, ...)                              \
    []() noexcept -> const ::unicon::uany_static_method* {                                  \
        static const ::unicon::uany_static_method* handle =                                 \
            ::unicon::find_static_method_handle<Type, Ret, __VA_ARGS__>(Key);               \
        return handle;                                                                      \
    }()
#define UANY_INVOKE_STATIC(Type, Ret, Name, ...)                                            \
    ::unicon::invoke_static_method<Type, Ret>(Name, __VA_ARGS__)
#define UANY_INVOKE_STATIC_HANDLE(Ret, Handle, ...)                                         \
    ::unicon::invoke_static_method_handle<Ret>(Handle, __VA_ARGS__)

// 생성자 핸들 조회 매크로.
#define UANY_FIND_CTOR(Type) ::unicon::find_constructor_handle<Type>()
#define UANY_FIND_CTOR_ARGS(Type, ...)                                                      \
    ::unicon::find_constructor_handle<Type, __VA_ARGS__>()
#define UANY_INVOKE_CTOR(Type, AnyValue) ::unicon::invoke_constructor<Type>(AnyValue)
#define UANY_INVOKE_CTOR_ARGS(Type, AnyValue, ...)                                          \
    ::unicon::invoke_constructor<Type>(AnyValue, __VA_ARGS__)
#define UANY_CONSTRUCT(Type, ...) ::unicon::construct<Type>(__VA_ARGS__)

// 타입 리플렉션 등록 매크로.
#define UANY_REFLECT(Type, ...)                                                             \
    UANY_DETAIL_REFLECT_IMPL(Type, ::unicon::detail::type_name<Type>(), __VA_ARGS__)

#define UANY_REFLECT_NAMED(Type, Name, ...)                                                 \
    UANY_DETAIL_REFLECT_IMPL(Type, Name, __VA_ARGS__)

#define UANY_DETAIL_REFLECT_IMPL(Type, Name, ...)                                           \
    UANY_DETAIL_REFLECT_IMPL2(Type, Name, __COUNTER__, __VA_ARGS__)

#define UANY_DETAIL_REFLECT_IMPL2(Type, Name, Id, ...)                                      \
    [[maybe_unused]] inline const ::unicon::uany_field                                      \
        UANY_DETAIL_CONCAT(_uany_fields_, Id)[] = { __VA_ARGS__ };                          \
    [[maybe_unused]] inline const std::size_t                                               \
        UANY_DETAIL_CONCAT(_uany_field_count_, Id) =                                        \
            sizeof(UANY_DETAIL_CONCAT(_uany_fields_, Id)) /                                 \
            sizeof(UANY_DETAIL_CONCAT(_uany_fields_, Id)[0]);                               \
    [[maybe_unused]] inline const auto                                                      \
        UANY_DETAIL_CONCAT(_uany_field_index_, Id) =                                        \
            ::unicon::detail::make_field_index(                                             \
                UANY_DETAIL_CONCAT(_uany_fields_, Id));                                     \
    [[maybe_unused]] inline const ::unicon::uany_method_info*                               \
        UANY_DETAIL_CONCAT(_uany_method_info_ptr_, Id) =                                    \
            &::unicon::detail::method_info<Type>();                                         \
    [[maybe_unused]] inline const ::unicon::uany_static_method_info*                        \
        UANY_DETAIL_CONCAT(_uany_static_method_info_ptr_, Id) =                             \
            &::unicon::detail::static_method_info<Type>();                                  \
    [[maybe_unused]] inline const ::unicon::uany_constructor_info*                          \
        UANY_DETAIL_CONCAT(_uany_constructor_info_ptr_, Id) =                               \
            &::unicon::detail::constructor_info<Type>();                                    \
    [[maybe_unused]] inline const ::unicon::uany_base_info*                                 \
        UANY_DETAIL_CONCAT(_uany_base_info_ptr_, Id) =                                      \
            &::unicon::detail::base_info<Type>();                                           \
    [[maybe_unused]] inline const ::unicon::uany_attribute_view                             \
        UANY_DETAIL_CONCAT(_uany_type_attrs_, Id) =                                         \
            ::unicon::detail::type_attributes<Type>();                                      \
    [[maybe_unused]] inline const ::unicon::uany_type_info                                  \
        UANY_DETAIL_CONCAT(_uany_reflect_, Id) = {                                          \
            Name,                                                                           \
            sizeof(Type),                                                                   \
            alignof(Type),                                                                  \
            UANY_DETAIL_CONCAT(_uany_field_count_, Id),                                     \
            UANY_DETAIL_CONCAT(_uany_fields_, Id),                                          \
            UANY_DETAIL_CONCAT(_uany_field_count_, Id) ?                                    \
                UANY_DETAIL_CONCAT(_uany_field_index_, Id).data() : nullptr,                \
            UANY_DETAIL_CONCAT(_uany_method_info_ptr_, Id),                                 \
            UANY_DETAIL_CONCAT(_uany_static_method_info_ptr_, Id),                          \
            UANY_DETAIL_CONCAT(_uany_constructor_info_ptr_, Id),                            \
            UANY_DETAIL_CONCAT(_uany_base_info_ptr_, Id),                                   \
            UANY_DETAIL_CONCAT(_uany_type_attrs_, Id)                                       \
        };                                                                                  \
    [[maybe_unused]] inline constexpr const ::unicon::uany_type_info&                       \
        uany_reflect(Type*) noexcept {                                                      \
            return UANY_DETAIL_CONCAT(_uany_reflect_, Id);                                  \
        }

#define UANY_METHODS(Type, ...)                                                             \
    UANY_DETAIL_METHODS_IMPL(Type, __COUNTER__, __VA_ARGS__)

#define UANY_DETAIL_METHODS_IMPL(Type, Id, ...)                                             \
    [[maybe_unused]] inline const ::unicon::uany_method                                     \
        UANY_DETAIL_CONCAT(_uany_methods_, Id)[] = { __VA_ARGS__ };                         \
    [[maybe_unused]] inline const std::size_t                                               \
        UANY_DETAIL_CONCAT(_uany_method_count_, Id) =                                       \
            sizeof(UANY_DETAIL_CONCAT(_uany_methods_, Id)) /                                \
            sizeof(UANY_DETAIL_CONCAT(_uany_methods_, Id)[0]);                              \
    [[maybe_unused]] inline const auto                                                      \
        UANY_DETAIL_CONCAT(_uany_method_index_, Id) =                                       \
            ::unicon::detail::make_method_index(                                            \
                UANY_DETAIL_CONCAT(_uany_methods_, Id));                                    \
    [[maybe_unused]] inline const ::unicon::uany_method_info                                \
        UANY_DETAIL_CONCAT(_uany_method_info_, Id) = {                                      \
            UANY_DETAIL_CONCAT(_uany_method_count_, Id),                                    \
            UANY_DETAIL_CONCAT(_uany_methods_, Id),                                         \
            UANY_DETAIL_CONCAT(_uany_method_count_, Id) ?                                   \
                UANY_DETAIL_CONCAT(_uany_method_index_, Id).data() : nullptr                \
        };                                                                                  \
    [[maybe_unused]] inline constexpr const ::unicon::uany_method_info&                     \
        uany_methods(Type*) noexcept {                                                      \
            return UANY_DETAIL_CONCAT(_uany_method_info_, Id);                              \
        }

#define UANY_STATIC_METHODS(Type, ...)                                                      \
    UANY_DETAIL_STATIC_METHODS_IMPL(Type, __COUNTER__, __VA_ARGS__)

#define UANY_DETAIL_STATIC_METHODS_IMPL(Type, Id, ...)                                      \
    [[maybe_unused]] inline const ::unicon::uany_static_method                              \
        UANY_DETAIL_CONCAT(_uany_static_methods_, Id)[] = { __VA_ARGS__ };                  \
    [[maybe_unused]] inline const std::size_t                                               \
        UANY_DETAIL_CONCAT(_uany_static_method_count_, Id) =                                \
            sizeof(UANY_DETAIL_CONCAT(_uany_static_methods_, Id)) /                         \
            sizeof(UANY_DETAIL_CONCAT(_uany_static_methods_, Id)[0]);                       \
    [[maybe_unused]] inline const auto                                                      \
        UANY_DETAIL_CONCAT(_uany_static_method_index_, Id) =                                \
            ::unicon::detail::make_static_method_index(                                     \
                UANY_DETAIL_CONCAT(_uany_static_methods_, Id));                             \
    [[maybe_unused]] inline const ::unicon::uany_static_method_info                         \
        UANY_DETAIL_CONCAT(_uany_static_method_info_, Id) = {                               \
            UANY_DETAIL_CONCAT(_uany_static_method_count_, Id),                             \
            UANY_DETAIL_CONCAT(_uany_static_methods_, Id),                                  \
            UANY_DETAIL_CONCAT(_uany_static_method_count_, Id) ?                            \
                UANY_DETAIL_CONCAT(_uany_static_method_index_, Id).data() : nullptr         \
        };                                                                                  \
    [[maybe_unused]] inline constexpr const ::unicon::uany_static_method_info&              \
        uany_static_methods(Type*) noexcept {                                               \
            return UANY_DETAIL_CONCAT(_uany_static_method_info_, Id);                       \
        }

#define UANY_CTORS(Type, ...)                                                               \
    UANY_DETAIL_CTORS_IMPL(Type, __COUNTER__, __VA_ARGS__)

#define UANY_CONSTRUCTORS(Type, ...) UANY_CTORS(Type, __VA_ARGS__)

#define UANY_DETAIL_CTORS_IMPL(Type, Id, ...)                                               \
    [[maybe_unused]] inline const ::unicon::uany_constructor                                \
        UANY_DETAIL_CONCAT(_uany_ctors_, Id)[] = { __VA_ARGS__ };                           \
    [[maybe_unused]] inline const std::size_t                                               \
        UANY_DETAIL_CONCAT(_uany_ctor_count_, Id) =                                         \
            sizeof(UANY_DETAIL_CONCAT(_uany_ctors_, Id)) /                                  \
            sizeof(UANY_DETAIL_CONCAT(_uany_ctors_, Id)[0]);                                \
    [[maybe_unused]] inline const auto                                                      \
        UANY_DETAIL_CONCAT(_uany_ctor_index_, Id) =                                         \
            ::unicon::detail::make_ctor_index(                                              \
                UANY_DETAIL_CONCAT(_uany_ctors_, Id));                                      \
    [[maybe_unused]] inline const ::unicon::uany_constructor_info                           \
        UANY_DETAIL_CONCAT(_uany_constructor_info_, Id) = {                                 \
            UANY_DETAIL_CONCAT(_uany_ctor_count_, Id),                                      \
            UANY_DETAIL_CONCAT(_uany_ctors_, Id),                                           \
            UANY_DETAIL_CONCAT(_uany_ctor_count_, Id) ?                                     \
                UANY_DETAIL_CONCAT(_uany_ctor_index_, Id).data() : nullptr                  \
        };                                                                                  \
    [[maybe_unused]] inline constexpr const ::unicon::uany_constructor_info&                \
        uany_constructors(Type*) noexcept {                                                 \
            return UANY_DETAIL_CONCAT(_uany_constructor_info_, Id);                         \
        }

#define UANY_BASES(Type, ...)                                                               \
    UANY_DETAIL_BASES_IMPL(Type, __COUNTER__, __VA_ARGS__)

#define UANY_DETAIL_BASES_IMPL(Type, Id, ...)                                               \
    [[maybe_unused]] inline const ::unicon::uany_base                                       \
        UANY_DETAIL_CONCAT(_uany_bases_, Id)[] = { __VA_ARGS__ };                           \
    [[maybe_unused]] inline const std::size_t                                               \
        UANY_DETAIL_CONCAT(_uany_base_count_, Id) =                                         \
            sizeof(UANY_DETAIL_CONCAT(_uany_bases_, Id)) /                                  \
            sizeof(UANY_DETAIL_CONCAT(_uany_bases_, Id)[0]);                                \
    [[maybe_unused]] inline const ::unicon::uany_base_info                                  \
        UANY_DETAIL_CONCAT(_uany_base_info_, Id) = {                                        \
            UANY_DETAIL_CONCAT(_uany_base_count_, Id),                                      \
            UANY_DETAIL_CONCAT(_uany_bases_, Id)                                            \
        };                                                                                  \
    [[maybe_unused]] inline constexpr const ::unicon::uany_base_info&                       \
        uany_bases(Type*) noexcept {                                                        \
            return UANY_DETAIL_CONCAT(_uany_base_info_, Id);                                \
        }

#define UANY_TYPE_ATTRIBUTES(Type, ...)                                                     \
    UANY_DETAIL_TYPE_ATTRIBUTES_IMPL(Type, __COUNTER__, __VA_ARGS__)

#define UANY_DETAIL_TYPE_ATTRIBUTES_IMPL(Type, Id, ...)                                     \
    [[maybe_unused]] inline constexpr ::unicon::uany_attribute                              \
        UANY_DETAIL_CONCAT(_uany_type_attrs_arr_, Id)[] = { __VA_ARGS__ };                  \
    [[maybe_unused]] inline constexpr ::unicon::uany_attribute_view                         \
        UANY_DETAIL_CONCAT(_uany_type_attrs_view_, Id) =                                    \
            ::unicon::detail::attribute_view(                                               \
                UANY_DETAIL_CONCAT(_uany_type_attrs_arr_, Id));                             \
    [[maybe_unused]] inline constexpr ::unicon::uany_attribute_view                         \
        uany_type_attributes(Type*) noexcept {                                              \
            return UANY_DETAIL_CONCAT(_uany_type_attrs_view_, Id);                          \
        }
