// RTTI 없이 동작하는 고성능 any와 경량 리플렉션을 제공합니다.
export module unicon_any;

import std;

export namespace unicon {
    using uany_tag_t = std::int_fast32_t;

    // 타입 식별자(런타임 비교용).
    struct uany_type {
        const void* id = nullptr;

        constexpr bool operator==(const uany_type& other) const noexcept {
            return id == other.id;
        }
        constexpr bool operator!=(const uany_type& other) const noexcept {
            return id != other.id;
        }
    };

    struct uany_type_info;

    inline constexpr std::size_t uany_invalid_offset = static_cast<std::size_t>(-1);

    struct uany_name_key {
        std::string_view   name{};
        std::uint_fast32_t hash = 0;
    };

    // 리플렉션 속성(이름/값).
    struct uany_attribute {
        std::string_view name{};
        std::string_view value{};
    };

    struct uany_attribute_view {
        std::size_t            count      = 0;
        const uany_attribute*  attributes = nullptr;
    };

    // 필드 메타데이터.
    struct uany_field {
        std::string_view                 name{};
        std::uint_fast32_t               name_hash  = 0;
        std::size_t                      offset     = uany_invalid_offset;
        const uany_type*                 type       = nullptr;
        void* (*get_ptr)(void*) noexcept = nullptr;
        const void* (*get_cptr)(const void*) noexcept = nullptr;
        uany_attribute_view              attributes{};
    };

    enum class uany_ref_qualifier : std::uint_fast8_t {
        none,
        lvalue,
        rvalue
    };

    enum class uany_method_flags : std::uint_fast8_t {
        none = 0,
        is_const = 1 << 0,
        is_volatile = 1 << 1,
        is_lvalue = 1 << 2,
        is_rvalue = 1 << 3
    };

    constexpr uany_method_flags operator|(uany_method_flags lhs, uany_method_flags rhs) noexcept {
        return static_cast<uany_method_flags>(
            static_cast<std::uint_fast8_t>(lhs) | static_cast<std::uint_fast8_t>(rhs));
    }

    constexpr uany_method_flags& operator|=(uany_method_flags& lhs,
                                            uany_method_flags rhs) noexcept {
        lhs = lhs | rhs;
        return lhs;
    }

    constexpr bool has_flag(uany_method_flags value, uany_method_flags flag) noexcept {
        return (static_cast<std::uint_fast8_t>(value) &
                static_cast<std::uint_fast8_t>(flag)) != 0;
    }

    constexpr bool has_all_flags(uany_method_flags value, uany_method_flags flags) noexcept {
        return (static_cast<std::uint_fast8_t>(value) &
                static_cast<std::uint_fast8_t>(flags)) ==
               static_cast<std::uint_fast8_t>(flags);
    }

    // 멤버 함수 메타데이터.
    struct uany_method {
        std::string_view                      name{};
        std::uint_fast32_t                    name_hash   = 0;
        const void*                           signature   = nullptr;
        const uany_type*                      return_type = nullptr;
        const uany_type* const*               param_types = nullptr;
        std::size_t                           param_count = 0;
        uany_method_flags                     flags       = uany_method_flags::none;
        void (*invoke_mut)(void*, void*, void**) noexcept = nullptr;
        void (*invoke_const)(const void*, void*, void**) noexcept = nullptr;
        uany_attribute_view                   attributes{};
    };

    // 정적 함수 메타데이터.
    struct uany_static_method {
        std::string_view                 name{};
        std::uint_fast32_t               name_hash   = 0;
        const void*                      signature   = nullptr;
        const uany_type*                 return_type = nullptr;
        const uany_type* const*          param_types = nullptr;
        std::size_t                      param_count = 0;
        void (*invoke)(void*, void**) noexcept = nullptr;
        uany_attribute_view              attributes{};
    };

    // 생성자 메타데이터.
    struct uany_constructor {
        const void*                      signature   = nullptr;
        const uany_type* const*          param_types = nullptr;
        std::size_t                      param_count = 0;
        void (*construct_uany)(void*, void**) noexcept = nullptr;
        uany_attribute_view              attributes{};
    };

    // 필드 접근 결과(베이스 업캐스트 포함).
    struct uany_field_access {
        const uany_field*  field = nullptr;
        void*              obj   = nullptr;
        const void*        cobj  = nullptr;
    };

    // 메서드 접근 결과(베이스 업캐스트 포함).
    struct uany_method_access {
        const uany_method* method = nullptr;
        void*              obj    = nullptr;
        const void*        cobj   = nullptr;
    };

    // 상속 관계 메타데이터.
    struct uany_base {
        const uany_type_info*               info = nullptr;
        void* (*upcast)(void*) noexcept     = nullptr;
        const void* (*upcast_cptr)(const void*) noexcept = nullptr;
    };

    // 타입 메타데이터(필드/메서드/베이스/속성 포함).
    struct uany_type_info {
        std::string_view                      name{};
        std::size_t                           size               = 0;
        std::size_t                           alignment          = 0;
        std::size_t                           field_count        = 0;
        const uany_field*                     fields             = nullptr;
        const std::size_t*                    field_index        = nullptr;
        const struct uany_method_info*        methods            = nullptr;
        const struct uany_static_method_info* static_methods     = nullptr;
        const struct uany_constructor_info*   constructors       = nullptr;
        const struct uany_base_info*          bases              = nullptr;
        uany_attribute_view                   attributes{};
        mutable std::atomic<const void*>      flat_field_cache{ nullptr };
        mutable std::atomic<const void*>      flat_method_cache{ nullptr };
    };

    // 메서드 테이블 메타데이터.
    struct uany_method_info {
        std::size_t         method_count = 0;
        const uany_method*  methods      = nullptr;
        const std::size_t*  method_index = nullptr;
    };

    // 정적 메서드 테이블 메타데이터.
    struct uany_static_method_info {
        std::size_t               method_count = 0;
        const uany_static_method* methods      = nullptr;
        const std::size_t*        method_index = nullptr;
    };

    // 생성자 테이블 메타데이터.
    struct uany_constructor_info {
        std::size_t             ctor_count = 0;
        const uany_constructor* ctors      = nullptr;
        const std::size_t*      ctor_index = nullptr;
    };

    // 베이스 타입 테이블 메타데이터.
    struct uany_base_info {
        std::size_t       base_count = 0;
        const uany_base*  bases      = nullptr;
    };

    enum class uany_reset_policy : std::uint_fast8_t {
        release,
        keep_storage
    };

    // 내부 구현 헬퍼 모음.
    namespace detail {
        template <typename...>
        struct type_list {};

        template <typename>
        struct member_traits;

        template <typename T, typename FieldT>
        struct member_traits<FieldT T::*> {
            using class_type = T;
            using field_type = FieldT;
        };

        template <auto Member>
        void* field_ptr(void* obj) noexcept {
            using traits = member_traits<decltype(Member)>;
            using T = typename traits::class_type;
            return &(static_cast<T*>(obj)->*Member);
        }

        template <auto Member>
        const void* field_cptr(const void* obj) noexcept {
            using traits = member_traits<decltype(Member)>;
            using T = typename traits::class_type;
            return &(static_cast<const T*>(obj)->*Member);
        }

        constexpr std::string_view strip_type_prefix(std::string_view name) noexcept {
            constexpr std::string_view prefixes[] = { "struct ", "class ", "enum ", "union " };
            for (std::string_view prefix : prefixes) {
                if (name.starts_with(prefix)) {
                    return name.substr(prefix.size());
                }
            }
            return name;
        }

        template <typename T>
        consteval std::string_view type_name() noexcept {
#if defined(_MSC_VER)
            constexpr std::string_view sig = __FUNCSIG__;
            constexpr std::string_view prefix = "type_name<";
            constexpr std::string_view suffix = ">(void)";
            const std::size_t start = sig.find(prefix) + prefix.size();
            const std::size_t end = sig.rfind(suffix);
            return strip_type_prefix(sig.substr(start, end - start));
#elif defined(__clang__) || defined(__GNUC__)
            constexpr std::string_view sig = __PRETTY_FUNCTION__;
            constexpr std::string_view prefix = "type_name() [T = ";
            constexpr std::string_view suffix = "]";
            const std::size_t start = sig.find(prefix) + prefix.size();
            const std::size_t end = sig.rfind(suffix);
            return strip_type_prefix(sig.substr(start, end - start));
#else
            return {};
#endif
        }

        template <auto Member>
        consteval std::string_view member_name() noexcept {
#if defined(_MSC_VER)
            constexpr std::string_view sig = __FUNCSIG__;
            constexpr std::string_view marker = "member_name<";
            const std::size_t start = sig.find(marker) + marker.size();
            const std::size_t end = sig.rfind(">(void)");
            const std::string_view full = sig.substr(start, end - start);
            const std::size_t colon = full.rfind("::");
            return (colon == std::string_view::npos) ? full : full.substr(colon + 2);
#elif defined(__clang__) || defined(__GNUC__)
            constexpr std::string_view sig = __PRETTY_FUNCTION__;
            constexpr std::string_view marker = "member_name() [Member = ";
            const std::size_t start = sig.find(marker) + marker.size();
            const std::size_t end = sig.rfind("]");
            const std::string_view full = sig.substr(start, end - start);
            const std::size_t colon = full.rfind("::");
            return (colon == std::string_view::npos) ? full : full.substr(colon + 2);
#else
            return {};
#endif
        }

        constexpr std::uint_fast32_t hash_name(std::string_view name) noexcept {
            std::uint_fast32_t hash = 2166136261u;
            for (char c : name) {
                hash ^= static_cast<std::uint8_t>(c);
                hash *= 16777619u;
            }
            return hash;
        }

        constexpr uany_attribute_view no_attributes() noexcept {
            return uany_attribute_view{0, nullptr};
        }

        template <std::size_t Count>
        constexpr uany_attribute_view attribute_view(
            const uany_attribute (&attrs)[Count]) noexcept {
            return uany_attribute_view{Count, attrs};
        }

        template <typename Entry, std::size_t Count>
        // 이름 해시 기준으로 정렬된 인덱스를 만들어 빠른 탐색에 사용합니다.
        inline std::array<std::size_t, Count> make_name_index(
            const Entry (&entries)[Count]) noexcept {
            std::array<std::size_t, Count> index{};
            for (std::size_t i = 0; i < Count; ++i) {
                index[i] = i;
            }
            std::sort(index.begin(), index.end(),
                      [&](std::size_t left, std::size_t right) {
                          return entries[left].name_hash < entries[right].name_hash;
                      });
            return index;
        }

        template <std::size_t Count>
        inline std::array<std::size_t, Count> make_field_index(
            const uany_field (&fields)[Count]) noexcept {
            return make_name_index(fields);
        }

        template <std::size_t Count>
        inline std::array<std::size_t, Count> make_method_index(
            const uany_method (&methods)[Count]) noexcept {
            return make_name_index(methods);
        }

        template <std::size_t Count>
        inline std::array<std::size_t, Count> make_static_method_index(
            const uany_static_method (&methods)[Count]) noexcept {
            return make_name_index(methods);
        }

        template <std::size_t Count>
        inline std::array<std::size_t, Count> make_ctor_index(
            const uany_constructor (&ctors)[Count]) noexcept {
            std::array<std::size_t, Count> index{};
            for (std::size_t i = 0; i < Count; ++i) {
                index[i] = i;
            }
            std::sort(index.begin(), index.end(),
                      [&](std::size_t left, std::size_t right) {
                          return ctors[left].signature < ctors[right].signature;
                      });
            return index;
        }

        template <typename T>
        std::atomic<const uany_type_info*>& type_info_ptr() noexcept {
            static std::atomic<const uany_type_info*> ptr{ nullptr };
            return ptr;
        }

        template <typename T>
        struct type_id_holder {
            static inline constexpr uany_tag_t id = 0;
            static inline constexpr uany_type info{ &id };
        };

        template <typename T>
        constexpr const uany_type& type_id() noexcept {
            return type_id_holder<T>::info;
        }

        struct void_type_holder {
            static inline constexpr uany_tag_t id = 0;
            static inline constexpr uany_type info{ &id };
        };

        constexpr const uany_type& void_type() noexcept {
            return void_type_holder::info;
        }

        template <typename T>
        struct method_signature_id_holder {
            static inline constexpr uany_tag_t id = 0;
        };

        template <typename T>
        struct ctor_signature_id_holder {
            static inline constexpr uany_tag_t id = 0;
        };

        template <typename Ret, typename... Args>
        constexpr const void* method_signature_id() noexcept {
            using Key = type_list<std::remove_cvref_t<Ret>, std::remove_cvref_t<Args>...>;
            return &method_signature_id_holder<Key>::id;
        }

        template <typename... Args>
        constexpr const void* ctor_signature_id() noexcept {
            using Key = type_list<std::remove_cvref_t<Args>...>;
            return &ctor_signature_id_holder<Key>::id;
        }

        template <typename... Args>
        inline const uany_type* const* param_types() noexcept {
            static const std::array<const uany_type*, sizeof...(Args)> types = {
                &type_id<std::remove_cvref_t<Args>>()...
            };
            return types.data();
        }

        template <typename Ret>
        inline const uany_type* return_type() noexcept {
            if constexpr (std::is_void_v<Ret>) {
                return &void_type();
            } else {
                return &type_id<std::remove_cvref_t<Ret>>();
            }
        }

        template <typename Derived, typename Base>
        void* upcast_base(void* obj) noexcept {
            return static_cast<Base*>(static_cast<Derived*>(obj));
        }

        template <typename Derived, typename Base>
        const void* upcast_base_cptr(const void* obj) noexcept {
            return static_cast<const Base*>(static_cast<const Derived*>(obj));
        }

        template <typename Arg>
        constexpr Arg&& arg_from_ptr(void* ptr) noexcept {
            using Raw = std::remove_reference_t<Arg>;
            return static_cast<Arg&&>(*static_cast<Raw*>(ptr));
        }

        template <typename>
        struct function_traits;

        template <typename R, typename... Args>
        struct function_traits<R (*)(Args...)> {
            using return_type = R;
            using args = type_list<Args...>;
            static constexpr bool is_noexcept = false;
        };

        template <typename R, typename... Args>
        struct function_traits<R (*)(Args...) noexcept> {
            using return_type = R;
            using args = type_list<Args...>;
            static constexpr bool is_noexcept = true;
        };

        template <typename>
        struct method_traits;

        template <typename>
        struct is_supported_method : std::false_type {};

        template <typename R,
                  typename C,
                  bool IsConst,
                  bool IsVolatile,
                  uany_ref_qualifier Ref,
                  bool IsNoexcept,
                  typename... Args>
        struct method_traits_impl {
            using class_type = C;
            using return_type = R;
            using args = type_list<Args...>;
            static constexpr bool is_const = IsConst;
            static constexpr bool is_volatile = IsVolatile;
            static constexpr uany_ref_qualifier ref = Ref;
            static constexpr bool is_noexcept = IsNoexcept;
        };

#define UANY_DETAIL_METHOD_TRAITS(cv, is_const_v, is_volatile_v, ref, ref_enum, noexc, is_noexc) \
        template <typename R, typename C, typename... Args>                                       \
        struct method_traits<R (C::*)(Args...) cv ref noexc>                                      \
            : method_traits_impl<R, C, is_const_v, is_volatile_v, ref_enum, is_noexc, Args...> {}; \
        template <typename R, typename C, typename... Args>                                       \
        struct is_supported_method<R (C::*)(Args...) cv ref noexc> : std::true_type {}

        UANY_DETAIL_METHOD_TRAITS(, false, false, , uany_ref_qualifier::none, , false);
        UANY_DETAIL_METHOD_TRAITS(const, true, false, , uany_ref_qualifier::none, , false);
        UANY_DETAIL_METHOD_TRAITS(volatile, false, true, , uany_ref_qualifier::none, , false);
        UANY_DETAIL_METHOD_TRAITS(const volatile, true, true, , uany_ref_qualifier::none, , false);
        UANY_DETAIL_METHOD_TRAITS(, false, false, &, uany_ref_qualifier::lvalue, , false);
        UANY_DETAIL_METHOD_TRAITS(const, true, false, &, uany_ref_qualifier::lvalue, , false);
        UANY_DETAIL_METHOD_TRAITS(volatile, false, true, &, uany_ref_qualifier::lvalue, , false);
        UANY_DETAIL_METHOD_TRAITS(const volatile, true, true, &, uany_ref_qualifier::lvalue, , false);
        UANY_DETAIL_METHOD_TRAITS(, false, false, &&, uany_ref_qualifier::rvalue, , false);
        UANY_DETAIL_METHOD_TRAITS(const, true, false, &&, uany_ref_qualifier::rvalue, , false);
        UANY_DETAIL_METHOD_TRAITS(volatile, false, true, &&, uany_ref_qualifier::rvalue, , false);
        UANY_DETAIL_METHOD_TRAITS(const volatile, true, true, &&, uany_ref_qualifier::rvalue, , false);
        UANY_DETAIL_METHOD_TRAITS(, false, false, , uany_ref_qualifier::none, noexcept, true);
        UANY_DETAIL_METHOD_TRAITS(const, true, false, , uany_ref_qualifier::none, noexcept, true);
        UANY_DETAIL_METHOD_TRAITS(volatile, false, true, , uany_ref_qualifier::none, noexcept, true);
        UANY_DETAIL_METHOD_TRAITS(const volatile, true, true, , uany_ref_qualifier::none, noexcept, true);
        UANY_DETAIL_METHOD_TRAITS(, false, false, &, uany_ref_qualifier::lvalue, noexcept, true);
        UANY_DETAIL_METHOD_TRAITS(const, true, false, &, uany_ref_qualifier::lvalue, noexcept, true);
        UANY_DETAIL_METHOD_TRAITS(volatile, false, true, &, uany_ref_qualifier::lvalue, noexcept, true);
        UANY_DETAIL_METHOD_TRAITS(const volatile, true, true, &, uany_ref_qualifier::lvalue, noexcept, true);
        UANY_DETAIL_METHOD_TRAITS(, false, false, &&, uany_ref_qualifier::rvalue, noexcept, true);
        UANY_DETAIL_METHOD_TRAITS(const, true, false, &&, uany_ref_qualifier::rvalue, noexcept, true);
        UANY_DETAIL_METHOD_TRAITS(volatile, false, true, &&, uany_ref_qualifier::rvalue, noexcept, true);
        UANY_DETAIL_METHOD_TRAITS(const volatile, true, true, &&, uany_ref_qualifier::rvalue, noexcept, true);

#undef UANY_DETAIL_METHOD_TRAITS

        template <typename T, bool IsVolatile, uany_ref_qualifier Ref>
        constexpr decltype(auto) ref_qualify(T* obj) noexcept {
            using Qual = std::conditional_t<IsVolatile, std::add_volatile_t<T>, T>;
            auto* qualified = static_cast<Qual*>(obj);
            if constexpr (Ref == uany_ref_qualifier::rvalue) {
                return std::move(*qualified);
            } else {
                return (*qualified);
            }
        }

        template <typename T, bool IsVolatile, uany_ref_qualifier Ref>
        constexpr decltype(auto) ref_qualify_const(const T* obj) noexcept {
            using Qual = std::conditional_t<IsVolatile, std::add_cv_t<T>, std::add_const_t<T>>;
            auto* qualified = static_cast<const Qual*>(obj);
            if constexpr (Ref == uany_ref_qualifier::rvalue) {
                return std::move(*qualified);
            } else {
                return (*qualified);
            }
        }

        template <auto Member,
                  typename Ret,
                  typename ClassT,
                  bool IsVolatile,
                  uany_ref_qualifier Ref,
                  typename... Args,
                  std::size_t... I>
        void invoke_member_impl(ClassT* obj, void* ret, void** args,
                                std::index_sequence<I...>) noexcept {
            if constexpr (std::is_void_v<Ret>) {
                (ref_qualify<ClassT, IsVolatile, Ref>(obj).*Member)(
                    arg_from_ptr<Args>(args[I])...);
            } else {
                *static_cast<Ret*>(ret) =
                    (ref_qualify<ClassT, IsVolatile, Ref>(obj).*Member)(
                        arg_from_ptr<Args>(args[I])...);
            }
        }

        template <auto Member,
                  typename Ret,
                  typename ClassT,
                  bool IsVolatile,
                  uany_ref_qualifier Ref,
                  typename... Args>
        void invoke_member(void* obj, void* ret, void** args) noexcept {
            invoke_member_impl<Member, Ret, ClassT, IsVolatile, Ref, Args...>(
                static_cast<ClassT*>(obj), ret, args, std::index_sequence_for<Args...>{});
        }

        template <auto Member,
                  typename Ret,
                  typename ClassT,
                  bool IsVolatile,
                  uany_ref_qualifier Ref,
                  typename... Args,
                  std::size_t... I>
        void invoke_member_const_impl(const ClassT* obj, void* ret, void** args,
                                      std::index_sequence<I...>) noexcept {
            if constexpr (std::is_void_v<Ret>) {
                (ref_qualify_const<ClassT, IsVolatile, Ref>(obj).*Member)(
                    arg_from_ptr<Args>(args[I])...);
            } else {
                *static_cast<Ret*>(ret) =
                    (ref_qualify_const<ClassT, IsVolatile, Ref>(obj).*Member)(
                        arg_from_ptr<Args>(args[I])...);
            }
        }

        template <auto Member,
                  typename Ret,
                  typename ClassT,
                  bool IsVolatile,
                  uany_ref_qualifier Ref,
                  typename... Args>
        void invoke_member_const(const void* obj, void* ret, void** args) noexcept {
            invoke_member_const_impl<Member, Ret, ClassT, IsVolatile, Ref, Args...>(
                static_cast<const ClassT*>(obj), ret, args, std::index_sequence_for<Args...>{});
        }

        template <auto Function, typename Ret, typename... Args, std::size_t... I>
        void invoke_function_impl(void* ret, void** args, std::index_sequence<I...>) noexcept {
            if constexpr (std::is_void_v<Ret>) {
                Function(arg_from_ptr<Args>(args[I])...);
            } else {
                *static_cast<Ret*>(ret) = Function(arg_from_ptr<Args>(args[I])...);
            }
        }

        template <auto Function, typename Ret, typename... Args>
        void invoke_function(void* ret, void** args) noexcept {
            invoke_function_impl<Function, Ret, Args...>(
                ret, args, std::index_sequence_for<Args...>{});
        }

        template <typename T>
        const uany_type_info& type_info() noexcept {
            if constexpr (requires {
                              { uany_reflect(static_cast<T*>(nullptr)) }
                              -> std::same_as<const uany_type_info&>;
                          }) {
                return uany_reflect(static_cast<T*>(nullptr));
            }
            if (const auto* info = type_info_ptr<T>().load(std::memory_order_acquire)) {
                return *info;
            }
            const auto& methods = method_info<T>();
            const auto& static_methods = static_method_info<T>();
            const auto& ctors = constructor_info<T>();
            const auto& bases = base_info<T>();
            const auto attrs = type_attributes<T>();
            static const uany_type_info info{
                {},
                sizeof(T),
                alignof(T),
                0,
                nullptr,
                nullptr,
                &methods,
                &static_methods,
                &ctors,
                &bases,
                attrs
            };
            return info;
        }

        template <typename T>
        inline const uany_method_info& method_info() noexcept {
            if constexpr (requires {
                              { uany_methods(static_cast<T*>(nullptr)) }
                              -> std::same_as<const uany_method_info&>;
                          }) {
                return uany_methods(static_cast<T*>(nullptr));
            }
            static const uany_method_info info{
                0,
                nullptr,
                nullptr
            };
            return info;
        }

        template <typename T>
        inline const uany_static_method_info& static_method_info() noexcept {
            if constexpr (requires {
                              { uany_static_methods(static_cast<T*>(nullptr)) }
                              -> std::same_as<const uany_static_method_info&>;
                          }) {
                return uany_static_methods(static_cast<T*>(nullptr));
            }
            static const uany_static_method_info info{
                0,
                nullptr,
                nullptr
            };
            return info;
        }

        template <typename T>
        inline const uany_constructor_info& constructor_info() noexcept {
            if constexpr (requires {
                              { uany_constructors(static_cast<T*>(nullptr)) }
                              -> std::same_as<const uany_constructor_info&>;
                          }) {
                return uany_constructors(static_cast<T*>(nullptr));
            }
            static const uany_constructor_info info{
                0,
                nullptr,
                nullptr
            };
            return info;
        }

        template <typename T>
        inline const uany_base_info& base_info() noexcept {
            if constexpr (requires {
                              { uany_bases(static_cast<T*>(nullptr)) }
                              -> std::same_as<const uany_base_info&>;
                          }) {
                return uany_bases(static_cast<T*>(nullptr));
            }
            static const uany_base_info info{
                0,
                nullptr
            };
            return info;
        }

        template <typename T>
        inline uany_attribute_view type_attributes() noexcept {
            if constexpr (requires {
                              { uany_type_attributes(static_cast<T*>(nullptr)) }
                              -> std::same_as<uany_attribute_view>;
                          }) {
                return uany_type_attributes(static_cast<T*>(nullptr));
            }
            return no_attributes();
        }

        // 베이스까지 합친 플랫 인덱스용 엔트리.
        struct flat_field_entry {
            std::string_view name{};
            std::uint_fast32_t name_hash = 0;
            const uany_field* field = nullptr;
            std::size_t chain_offset = 0;
            std::size_t chain_length = 0;
        };

        // 베이스까지 합친 플랫 메서드 엔트리.
        struct flat_method_entry {
            std::string_view name{};
            std::uint_fast32_t name_hash = 0;
            const uany_method* method = nullptr;
            std::size_t chain_offset = 0;
            std::size_t chain_length = 0;
        };

        struct flat_field_cache {
            std::vector<flat_field_entry> entries;
            std::vector<std::size_t> index;
            std::vector<const uany_base*> chains;
        };

        struct flat_method_cache {
            std::vector<flat_method_entry> entries;
            std::vector<std::size_t> index;
            std::vector<const uany_base*> chains;
        };

        inline void append_chain(std::vector<const uany_base*>& chains,
                                 const std::vector<const uany_base*>& stack,
                                 std::size_t& offset,
                                 std::size_t& length) {
            length = stack.size();
            if (length == 0) {
                offset = 0;
                return;
            }
            offset = chains.size();
            chains.insert(chains.end(), stack.begin(), stack.end());
        }

        inline void build_flat_fields(const uany_type_info& info,
                                      std::vector<flat_field_entry>& entries,
                                      std::vector<const uany_base*>& chains,
                                      std::vector<const uany_base*>& stack) {
            if (info.fields) {
                for (std::size_t i = 0; i < info.field_count; ++i) {
                    const uany_field& field = info.fields[i];
                    std::size_t offset = 0;
                    std::size_t length = 0;
                    append_chain(chains, stack, offset, length);
                    entries.push_back(flat_field_entry{
                        field.name,
                        field.name_hash,
                        &field,
                        offset,
                        length
                    });
                }
            }
            if (info.bases && info.bases->bases) {
                for (std::size_t i = 0; i < info.bases->base_count; ++i) {
                    const uany_base& base = info.bases->bases[i];
                    if (!base.info) {
                        continue;
                    }
                    stack.push_back(&base);
                    build_flat_fields(*base.info, entries, chains, stack);
                    stack.pop_back();
                }
            }
        }

        inline void build_flat_methods(const uany_type_info& info,
                                       std::vector<flat_method_entry>& entries,
                                       std::vector<const uany_base*>& chains,
                                       std::vector<const uany_base*>& stack) {
            if (info.methods && info.methods->methods) {
                for (std::size_t i = 0; i < info.methods->method_count; ++i) {
                    const uany_method& method = info.methods->methods[i];
                    std::size_t offset = 0;
                    std::size_t length = 0;
                    append_chain(chains, stack, offset, length);
                    entries.push_back(flat_method_entry{
                        method.name,
                        method.name_hash,
                        &method,
                        offset,
                        length
                    });
                }
            }
            if (info.bases && info.bases->bases) {
                for (std::size_t i = 0; i < info.bases->base_count; ++i) {
                    const uany_base& base = info.bases->bases[i];
                    if (!base.info) {
                        continue;
                    }
                    stack.push_back(&base);
                    build_flat_methods(*base.info, entries, chains, stack);
                    stack.pop_back();
                }
            }
        }

        // 플랫 필드 캐시를 1회 구성하고 재사용합니다.
        inline const flat_field_cache& get_flat_field_cache(const uany_type_info& info) {
            const auto* cached = static_cast<const flat_field_cache*>(
                info.flat_field_cache.load(std::memory_order_acquire));
            if (cached) {
                return *cached;
            }
            auto* cache = new flat_field_cache();
            std::vector<const uany_base*> stack;
            build_flat_fields(info, cache->entries, cache->chains, stack);
            cache->index.resize(cache->entries.size());
            for (std::size_t i = 0; i < cache->entries.size(); ++i) {
                cache->index[i] = i;
            }
            std::stable_sort(cache->index.begin(), cache->index.end(),
                             [&](std::size_t left, std::size_t right) {
                                 return cache->entries[left].name_hash <
                                        cache->entries[right].name_hash;
                             });
            const void* expected = nullptr;
            if (!info.flat_field_cache.compare_exchange_strong(
                    expected, cache, std::memory_order_release, std::memory_order_acquire)) {
                delete cache;
                return *static_cast<const flat_field_cache*>(expected);
            }
            return *cache;
        }

        // 플랫 메서드 캐시를 1회 구성하고 재사용합니다.
        inline const flat_method_cache& get_flat_method_cache(const uany_type_info& info) {
            const auto* cached = static_cast<const flat_method_cache*>(
                info.flat_method_cache.load(std::memory_order_acquire));
            if (cached) {
                return *cached;
            }
            auto* cache = new flat_method_cache();
            std::vector<const uany_base*> stack;
            build_flat_methods(info, cache->entries, cache->chains, stack);
            cache->index.resize(cache->entries.size());
            for (std::size_t i = 0; i < cache->entries.size(); ++i) {
                cache->index[i] = i;
            }
            std::stable_sort(cache->index.begin(), cache->index.end(),
                             [&](std::size_t left, std::size_t right) {
                                 return cache->entries[left].name_hash <
                                        cache->entries[right].name_hash;
                             });
            const void* expected = nullptr;
            if (!info.flat_method_cache.compare_exchange_strong(
                    expected, cache, std::memory_order_release, std::memory_order_acquire)) {
                delete cache;
                return *static_cast<const flat_method_cache*>(expected);
            }
            return *cache;
        }

        inline void* apply_chain(void* obj,
                                 const std::vector<const uany_base*>& chains,
                                 std::size_t offset,
                                 std::size_t length) noexcept {
            void* cur = obj;
            for (std::size_t i = 0; i < length; ++i) {
                const uany_base* base = chains[offset + i];
                if (!base || !base->upcast) {
                    return nullptr;
                }
                cur = base->upcast(cur);
            }
            return cur;
        }

        inline const void* apply_chain(const void* obj,
                                       const std::vector<const uany_base*>& chains,
                                       std::size_t offset,
                                       std::size_t length) noexcept {
            const void* cur = obj;
            for (std::size_t i = 0; i < length; ++i) {
                const uany_base* base = chains[offset + i];
                if (!base || !base->upcast_cptr) {
                    return nullptr;
                }
                cur = base->upcast_cptr(cur);
            }
            return cur;
        }
    } // namespace detail

    [[nodiscard]] constexpr uany_name_key name_key(std::string_view name) noexcept {
        return uany_name_key{ name, detail::hash_name(name) };
    }

    constexpr std::size_t default_inline_size = 4 * sizeof(void*);

    // SBO 기반 any 구현체.
    template <std::size_t InlineSize = default_inline_size,
              typename Allocator = std::allocator<std::byte>>
    class basic_uany {
    private:
        using self_type = basic_uany<InlineSize, Allocator>;
        using allocator_traits = std::allocator_traits<Allocator>;
        template <typename T>
        using rebind_alloc = typename allocator_traits::template rebind_alloc<T>;
        template <typename T>
        using rebind_traits = std::allocator_traits<rebind_alloc<T>>;

        struct vtable {
            void (*destroy)(self_type&) noexcept;
            void (*destroy_value)(self_type&) noexcept;
            void (*copy)(const self_type& src, self_type& dst);
            void (*move)(self_type& src, self_type& dst) noexcept;
            const uany_type* type;
            const uany_type_info* info;
            bool (*equals)(const self_type& lhs, const self_type& rhs);
            void (*deallocate)(self_type& self, void* ptr) noexcept;
            void (*swap_value)(self_type& lhs, self_type& rhs) noexcept;
            void (*assign_value)(self_type& self, void* src);
        };

        struct heap_cache_entry {
            const uany_type* type = nullptr;
            void* ptr = nullptr;
            void (*deallocate)(self_type& self, void* ptr) noexcept = nullptr;
        };

        [[no_unique_address]] Allocator alloc_{};
        alignas(std::max_align_t) std::byte storage_[InlineSize];
        void* data_ = nullptr;
        const vtable* vtable_ = nullptr;
        static constexpr std::size_t cache_capacity = 2;
        std::array<heap_cache_entry, cache_capacity> cache_{};
        std::size_t cache_size_ = 0;
        uany_reset_policy reset_policy_ = uany_reset_policy::keep_storage;

        void* storage_ptr() noexcept { return static_cast<void*>(storage_); }
        const void* storage_ptr() const noexcept { return static_cast<const void*>(storage_); }

        static const uany_type& empty_type() noexcept {
            static const uany_type info{ nullptr };
            return info;
        }

        template <typename T>
        static constexpr bool fits_inline() noexcept {
            return sizeof(T) <= InlineSize && alignof(T) <= alignof(std::max_align_t);
        }

        template <typename T>
        static T* as_ptr(void* ptr) noexcept {
            return std::launder(reinterpret_cast<T*>(ptr));
        }

        template <typename T>
        static const T* as_ptr(const void* ptr) noexcept {
            return std::launder(reinterpret_cast<const T*>(ptr));
        }

        template <typename T, typename Arg>
        static T& assign_single_arg(T* ptr, Arg&& arg) {
            using U = std::remove_cvref_t<Arg>;
            if constexpr (std::is_trivially_copyable_v<T> && std::is_same_v<U, T>) {
                std::memcpy(static_cast<void*>(ptr), std::addressof(arg), sizeof(T));
            } else {
                *ptr = std::forward<Arg>(arg);
            }
            return *ptr;
        }

        template <typename T>
        static void destroy_small(self_type& self) noexcept {
            if constexpr (!std::is_trivially_destructible_v<T>) {
                std::destroy_at(as_ptr<T>(self.data_));
            }
        }

        template <typename T>
        static void destroy_heap(self_type& self) noexcept {
            rebind_alloc<T> alloc(self.alloc_);
            if constexpr (!std::is_trivially_destructible_v<T>) {
                rebind_traits<T>::destroy(alloc, as_ptr<T>(self.data_));
            }
            rebind_traits<T>::deallocate(alloc, as_ptr<T>(self.data_), 1);
        }

        template <typename T>
        static void destroy_heap_value(self_type& self) noexcept {
            if constexpr (!std::is_trivially_destructible_v<T>) {
                rebind_alloc<T> alloc(self.alloc_);
                rebind_traits<T>::destroy(alloc, as_ptr<T>(self.data_));
            }
        }

        template <typename T>
        static void deallocate_heap(self_type& self, void* ptr) noexcept {
            rebind_alloc<T> alloc(self.alloc_);
            rebind_traits<T>::deallocate(alloc, static_cast<T*>(ptr), 1);
        }

        template <typename T>
        static void copy_small(const self_type& src, self_type& dst) {
            if constexpr (std::is_trivially_copyable_v<T>) {
                std::memcpy(dst.storage_ptr(), src.data_, sizeof(T));
                dst.data_ = dst.storage_ptr();
                dst.vtable_ = &small_vtable<T>();
            } else {
                new (dst.storage_ptr()) T(*as_ptr<T>(src.data_));
                dst.data_ = dst.storage_ptr();
                dst.vtable_ = &small_vtable<T>();
            }
        }

        template <typename T>
        static void copy_heap(const self_type& src, self_type& dst) {
            rebind_alloc<T> alloc(dst.alloc_);
            T* ptr = rebind_traits<T>::allocate(alloc, 1);
            try {
                if constexpr (std::is_trivially_copyable_v<T>) {
                    std::memcpy(ptr, src.data_, sizeof(T));
                } else {
                    rebind_traits<T>::construct(alloc, ptr, *as_ptr<T>(src.data_));
                }
            } catch (...) {
                rebind_traits<T>::deallocate(alloc, ptr, 1);
                throw;
            }
            dst.data_ = ptr;
            dst.vtable_ = &heap_vtable<T>();
        }

        template <typename T>
        static void move_small(self_type& src, self_type& dst) noexcept {
            if constexpr (std::is_trivially_copyable_v<T>) {
                std::memcpy(dst.storage_ptr(), src.data_, sizeof(T));
                dst.data_ = dst.storage_ptr();
                dst.vtable_ = &small_vtable<T>();
                src.data_ = nullptr;
                src.vtable_ = nullptr;
            } else {
                new (dst.storage_ptr()) T(std::move(*as_ptr<T>(src.data_)));
                dst.data_ = dst.storage_ptr();
                dst.vtable_ = &small_vtable<T>();
                std::destroy_at(as_ptr<T>(src.data_));
                src.data_ = nullptr;
                src.vtable_ = nullptr;
            }
        }

        template <typename T>
        static void move_heap(self_type& src, self_type& dst) noexcept {
            dst.data_ = src.data_;
            dst.vtable_ = &heap_vtable<T>();
            src.data_ = nullptr;
            src.vtable_ = nullptr;
        }

        template <typename T>
        static bool equals_impl(const self_type& lhs, const self_type& rhs) {
            if constexpr (std::equality_comparable<T>) {
                return *as_ptr<T>(lhs.data_) == *as_ptr<T>(rhs.data_);
            } else {
                return false;
            }
        }

        template <typename T>
        static void swap_value_impl(self_type& lhs, self_type& rhs) noexcept {
            if constexpr (std::is_trivially_copyable_v<T>) {
                alignas(T) std::byte tmp[sizeof(T)];
                std::memcpy(tmp, lhs.data_, sizeof(T));
                std::memcpy(lhs.data_, rhs.data_, sizeof(T));
                std::memcpy(rhs.data_, tmp, sizeof(T));
            } else {
                using std::swap;
                swap(*as_ptr<T>(lhs.data_), *as_ptr<T>(rhs.data_));
            }
        }

        template <typename T>
        static void assign_value_impl(self_type& self, void* src) {
            T* dst = as_ptr<T>(self.data_);
            T* value = static_cast<T*>(src);
            if constexpr (std::is_move_assignable_v<T>) {
                *dst = std::move(*value);
            } else {
                *dst = *value;
            }
        }

        template <typename T>
        static const vtable& small_vtable() noexcept {
            static const vtable table = {
                &destroy_small<T>,
                &destroy_small<T>,
                &copy_small<T>,
                &move_small<T>,
                &detail::type_id<T>(),
                &detail::type_info<T>(),
                &equals_impl<T>,
                nullptr,
                &swap_value_impl<T>,
                &assign_value_impl<T>,
            };
            return table;
        }

        template <typename T>
        static const vtable& heap_vtable() noexcept {
            static const vtable table = {
                &destroy_heap<T>,
                &destroy_heap_value<T>,
                &copy_heap<T>,
                &move_heap<T>,
                &detail::type_id<T>(),
                &detail::type_info<T>(),
                &equals_impl<T>,
                &deallocate_heap<T>,
                &swap_value_impl<T>,
                &assign_value_impl<T>,
            };
            return table;
        }

        void clear_cache() noexcept {
            for (std::size_t i = 0; i < cache_size_; ++i) {
                cache_[i].deallocate(*this, cache_[i].ptr);
            }
            cache_size_ = 0;
        }

        void cache_push(const uany_type* type,
                        void* ptr,
                        void (*deallocate)(self_type& self, void* ptr) noexcept) noexcept {
            if (!ptr || !deallocate) {
                return;
            }
            if (cache_size_ == cache_capacity) {
                cache_[0].deallocate(*this, cache_[0].ptr);
                cache_[0] = cache_[cache_size_ - 1];
                --cache_size_;
            }
            cache_[cache_size_++] = heap_cache_entry{type, ptr, deallocate};
        }

        void* cache_pop(const uany_type* type) noexcept {
            for (std::size_t i = 0; i < cache_size_; ++i) {
                if (cache_[i].type == type) {
                    void* ptr = cache_[i].ptr;
                    cache_[i] = cache_[cache_size_ - 1];
                    --cache_size_;
                    return ptr;
                }
            }
            return nullptr;
        }

        template <typename T, typename... Args>
        T& emplace_impl(Args&&... args) {
            if constexpr (fits_inline<T>()) {
                new (storage_ptr()) T(std::forward<Args>(args)...);
                data_ = storage_ptr();
                vtable_ = &small_vtable<T>();
            } else {
                if (void* cached = cache_pop(&detail::type_id<T>())) {
                    T* ptr = static_cast<T*>(cached);
                    try {
                        rebind_alloc<T> alloc(alloc_);
                        rebind_traits<T>::construct(alloc, ptr, std::forward<Args>(args)...);
                    } catch (...) {
                        deallocate_heap<T>(*this, cached);
                        throw;
                    }
                    data_ = ptr;
                    vtable_ = &heap_vtable<T>();
                    return *ptr;
                }
                rebind_alloc<T> alloc(alloc_);
                T* ptr = rebind_traits<T>::allocate(alloc, 1);
                try {
                    rebind_traits<T>::construct(alloc, ptr, std::forward<Args>(args)...);
                } catch (...) {
                    rebind_traits<T>::deallocate(alloc, ptr, 1);
                    throw;
                }
                data_ = ptr;
                vtable_ = &heap_vtable<T>();
            }
            return *as_ptr<T>(data_);
        }

        template <typename T, typename... Args>
        T& emplace_same_type(Args&&... args) {
            T* ptr = as_ptr<T>(data_);
            if constexpr (sizeof...(Args) == 1) {
                using First = std::tuple_element_t<0, std::tuple<Args...>>;
                if constexpr (std::is_assignable_v<T&, First>) {
                    return assign_single_arg(ptr, std::forward<Args>(args)...);
                }
            }
            if constexpr (std::is_constructible_v<T, Args...> &&
                          (std::is_move_assignable_v<T> || std::is_copy_assignable_v<T>)) {
                T tmp(std::forward<Args>(args)...);
                vtable_->assign_value(*this, &tmp);
                return *ptr;
            }
            if (data_ == storage_ptr()) {
                if constexpr (!std::is_trivially_destructible_v<T>) {
                    std::destroy_at(ptr);
                }
                std::construct_at(ptr, std::forward<Args>(args)...);
            } else {
                rebind_alloc<T> alloc(alloc_);
                if constexpr (!std::is_trivially_destructible_v<T>) {
                    rebind_traits<T>::destroy(alloc, ptr);
                }
                rebind_traits<T>::construct(alloc, ptr, std::forward<Args>(args)...);
            }
            return *ptr;
        }

        template <typename T>
        [[nodiscard]] bool is() const noexcept {
            using U = std::remove_cvref_t<T>;
            return vtable_ && vtable_->type == &detail::type_id<U>();
        }

        template <typename T, std::size_t S, typename A>
        friend T* uany_cast(basic_uany<S, A>* value) noexcept;
        template <typename T, std::size_t S, typename A>
        friend const T* uany_cast(const basic_uany<S, A>* value) noexcept;

    public:
        using allocator_type = Allocator;

        basic_uany() noexcept(std::is_nothrow_default_constructible_v<Allocator>) = default;

        explicit basic_uany(const Allocator& alloc) noexcept(std::is_nothrow_copy_constructible_v<Allocator>)
            : alloc_(alloc) {}

        basic_uany(std::allocator_arg_t, const Allocator& alloc) noexcept(std::is_nothrow_copy_constructible_v<Allocator>)
            : alloc_(alloc) {}

        basic_uany(const self_type& other)
            : alloc_(other.alloc_),
              reset_policy_(other.reset_policy_) {
            if (other.vtable_) {
                other.vtable_->copy(other, *this);
            }
        }

        basic_uany(self_type&& other) noexcept(std::is_nothrow_move_constructible_v<Allocator>)
            : alloc_(std::move(other.alloc_)),
              reset_policy_(other.reset_policy_) {
            if (other.cache_size_ != 0) {
                cache_ = other.cache_;
            }
            cache_size_ = other.cache_size_;
            other.cache_size_ = 0;
            if (other.vtable_) {
                other.vtable_->move(other, *this);
            }
        }

        template <typename T, typename U = std::decay_t<T>,
                  std::enable_if_t<!std::is_same_v<U, self_type> &&
                                       std::is_copy_constructible_v<U> &&
                                       std::is_constructible_v<U, T>,
                                   uany_tag_t> = 0>
        basic_uany(T&& value) {
            emplace<U>(std::forward<T>(value));
        }

        template <typename T, typename U = std::decay_t<T>,
                  std::enable_if_t<!std::is_same_v<U, self_type> &&
                                       std::is_copy_constructible_v<U> &&
                                       std::is_constructible_v<U, T>,
                                   uany_tag_t> = 0>
        basic_uany(std::allocator_arg_t, const Allocator& alloc, T&& value)
            : alloc_(alloc) {
            emplace<U>(std::forward<T>(value));
        }

        template <typename T, typename... Args,
                  std::enable_if_t<std::is_constructible_v<T, Args...>, uany_tag_t> = 0>
        explicit basic_uany(std::in_place_type_t<T>, Args&&... args) {
            emplace<T>(std::forward<Args>(args)...);
        }

        template <typename T, typename... Args,
                  std::enable_if_t<std::is_constructible_v<T, Args...>, uany_tag_t> = 0>
        explicit basic_uany(std::allocator_arg_t, const Allocator& alloc,
                            std::in_place_type_t<T>, Args&&... args)
            : alloc_(alloc) {
            emplace<T>(std::forward<Args>(args)...);
        }

        template <typename T, typename U, typename... Args,
                  std::enable_if_t<std::is_constructible_v<T, std::initializer_list<U>, Args...>,
                                   uany_tag_t> = 0>
        explicit basic_uany(std::in_place_type_t<T>, std::initializer_list<U> il, Args&&... args) {
            emplace<T>(il, std::forward<Args>(args)...);
        }

        template <typename T, typename U, typename... Args,
                  std::enable_if_t<std::is_constructible_v<T, std::initializer_list<U>, Args...>,
                                   uany_tag_t> = 0>
        explicit basic_uany(std::allocator_arg_t, const Allocator& alloc, std::in_place_type_t<T>,
                            std::initializer_list<U> il, Args&&... args)
            : alloc_(alloc) {
            emplace<T>(il, std::forward<Args>(args)...);
        }

        ~basic_uany() { reset(); }

        self_type& operator=(const self_type& other) {
            if (this == &other) {
                return *this;
            }
            reset();
            alloc_ = other.alloc_;
            reset_policy_ = other.reset_policy_;
            if (other.vtable_) {
                other.vtable_->copy(other, *this);
            }
            return *this;
        }

        self_type& operator=(self_type&& other) noexcept(std::is_nothrow_move_assignable_v<Allocator>) {
            if (this == &other) {
                return *this;
            }
            if constexpr (allocator_traits::is_always_equal::value) {
                const bool same_inline = vtable_ && vtable_ == other.vtable_ &&
                                         data_ == storage_ptr() &&
                                         other.data_ == other.storage_ptr();
                if (same_inline && cache_size_ == 0 && other.cache_size_ == 0 &&
                    reset_policy_ == other.reset_policy_) {
                    vtable_->assign_value(*this, other.data_);
                    other.vtable_->destroy(other);
                    other.data_ = nullptr;
                    other.vtable_ = nullptr;
                    return *this;
                }
            }
            reset();
            alloc_ = std::move(other.alloc_);
            reset_policy_ = other.reset_policy_;
            if (other.cache_size_ != 0) {
                cache_ = other.cache_;
            }
            cache_size_ = other.cache_size_;
            other.cache_size_ = 0;
            if (other.vtable_) {
                other.vtable_->move(other, *this);
            }
            return *this;
        }

        template <typename T, typename U = std::decay_t<T>,
                  std::enable_if_t<!std::is_same_v<U, self_type> &&
                                       std::is_copy_constructible_v<U> &&
                                       std::is_constructible_v<U, T>,
                                   uany_tag_t> = 0>
        self_type& operator=(T&& value) {
            emplace<U>(std::forward<T>(value));
            return *this;
        }

        [[nodiscard]] Allocator get_allocator() const noexcept { return alloc_; }

        void set_reset_policy(uany_reset_policy policy) noexcept { reset_policy_ = policy; }
        [[nodiscard]] uany_reset_policy get_reset_policy() const noexcept { return reset_policy_; }

        [[nodiscard]] bool has_value() const noexcept { return vtable_ != nullptr; }

        [[nodiscard]] const uany_type& type() const noexcept {
            return vtable_ ? *vtable_->type : empty_type();
        }

        [[nodiscard]] const uany_type_info* type_info() const noexcept {
            return vtable_ ? vtable_->info : nullptr;
        }

        // reset() destroys the value and follows the reset policy for heap storage.
        void reset() noexcept {
            if (reset_policy_ == uany_reset_policy::keep_storage) {
                reset_keep_storage();
                return;
            }
            if (vtable_) {
                vtable_->destroy(*this);
                vtable_ = nullptr;
                data_ = nullptr;
            }
            clear_cache();
        }

        // reset_keep_storage() destroys the value but keeps heap storage for reuse.
        void reset_keep_storage() noexcept {
            if (vtable_) {
                if (data_ == storage_ptr()) {
                    vtable_->destroy(*this);
                } else {
                    vtable_->destroy_value(*this);
                    cache_push(vtable_->type, data_, vtable_->deallocate);
                }
                vtable_ = nullptr;
                data_ = nullptr;
            }
        }

        // shrink_to_fit() releases cached heap storage without destroying the value.
        void shrink_to_fit() noexcept {
            clear_cache();
        }

        void swap(self_type& other) noexcept(std::is_nothrow_swappable_v<Allocator>) {
            if (this == &other) {
                return;
            }
            auto swap_meta = [&]() {
                if constexpr (allocator_traits::is_always_equal::value) {
                    if (cache_size_ == 0 && other.cache_size_ == 0 &&
                        reset_policy_ == other.reset_policy_) {
                        return;
                    }
                }
                std::swap(alloc_, other.alloc_);
                std::swap(cache_, other.cache_);
                std::swap(cache_size_, other.cache_size_);
                std::swap(reset_policy_, other.reset_policy_);
            };
            if (!vtable_) {
                if (other.vtable_) {
                    other.vtable_->move(other, *this);
                }
                swap_meta();
                return;
            }
            if (!other.vtable_) {
                vtable_->move(*this, other);
                swap_meta();
                return;
            }

            const bool this_inline = data_ == storage_ptr();
            const bool other_inline = other.data_ == other.storage_ptr();
            if (vtable_ == other.vtable_ && this_inline && other_inline) {
                vtable_->swap_value(*this, other);
                swap_meta();
                return;
            }
            if (!this_inline && !other_inline) {
                std::swap(data_, other.data_);
                std::swap(vtable_, other.vtable_);
                swap_meta();
                return;
            }

            self_type tmp(std::allocator_arg, alloc_);
            vtable_->move(*this, tmp);
            other.vtable_->move(other, *this);
            tmp.vtable_->move(tmp, other);
            swap_meta();
        }

        template <typename T, typename... Args>
        T& emplace(Args&&... args) {
            static_assert(!std::is_reference_v<T>, "unicon::basic_uany cannot hold references");
            using U = std::remove_cvref_t<T>;
            if (vtable_) {
                if constexpr (sizeof...(Args) == 1) {
                    using First = std::tuple_element_t<0, std::tuple<Args...>>;
                    if constexpr (std::is_assignable_v<U&, First>) {
                        if (vtable_ == &small_vtable<U>() || vtable_ == &heap_vtable<U>()) {
                            return assign_single_arg(as_ptr<U>(data_), std::forward<Args>(args)...);
                        }
                    }
                }
                if (vtable_->type == &detail::type_id<U>()) {
                    return emplace_same_type<U>(std::forward<Args>(args)...);
                }
            }
            reset_keep_storage();
            return emplace_impl<U>(std::forward<Args>(args)...);
        }

        template <typename T, typename U, typename... Args>
        T& emplace(std::initializer_list<U> il, Args&&... args) {
            static_assert(!std::is_reference_v<T>, "unicon::basic_uany cannot hold references");
            using V = std::remove_cvref_t<T>;
            if (vtable_ && vtable_->type == &detail::type_id<V>()) {
                return emplace_same_type<V>(il, std::forward<Args>(args)...);
            }
            reset_keep_storage();
            return emplace_impl<V>(il, std::forward<Args>(args)...);
        }

        [[nodiscard]] bool equals(const self_type& other) const {
            if (this == &other) {
                return true;
            }
            if (!vtable_ || !other.vtable_) {
                return vtable_ == other.vtable_;
            }
            if (vtable_->type != other.vtable_->type) {
                return false;
            }
            return vtable_->equals(*this, other);
        }

        [[nodiscard]] bool operator==(const self_type& other) const {
            return equals(other);
        }

        [[nodiscard]] bool operator!=(const self_type& other) const {
            return !equals(other);
        }
    };

    using uany = basic_uany<default_inline_size, std::allocator<std::byte>>;
    using uany_pmr = basic_uany<default_inline_size, std::pmr::polymorphic_allocator<std::byte>>;

    // pmr 기반 any 생성을 위한 풀 헬퍼.
    struct uany_pmr_pool {
        std::pmr::unsynchronized_pool_resource pool;

        explicit uany_pmr_pool(const std::pmr::pool_options& options = {})
            : pool(options) {}

        std::pmr::memory_resource* resource() noexcept { return &pool; }

        std::pmr::polymorphic_allocator<std::byte> allocator() noexcept {
            return std::pmr::polymorphic_allocator<std::byte>(&pool);
        }

        template <typename T, typename... Args>
        uany_pmr make(Args&&... args) {
            return uany_pmr(std::allocator_arg,
                            allocator(),
                            std::in_place_type<T>,
                            std::forward<Args>(args)...);
        }

        template <typename T, typename U, typename... Args>
        uany_pmr make(std::initializer_list<U> il, Args&&... args) {
            return uany_pmr(std::allocator_arg,
                            allocator(),
                            std::in_place_type<T>,
                            il,
                            std::forward<Args>(args)...);
        }
    };

    template <typename T, typename... Args>
    [[nodiscard]] uany make_uany(Args&&... args) {
        return uany(std::in_place_type<T>, std::forward<Args>(args)...);
    }

    template <typename T, typename U, typename... Args>
    [[nodiscard]] uany make_uany(std::initializer_list<U> il, Args&&... args) {
        return uany(std::in_place_type<T>, il, std::forward<Args>(args)...);
    }

    template <typename T, typename... Args>
    [[nodiscard]] uany_pmr make_uany_pmr(std::pmr::memory_resource* resource, Args&&... args) {
        return uany_pmr(std::allocator_arg,
                        std::pmr::polymorphic_allocator<std::byte>(resource),
                        std::in_place_type<T>,
                        std::forward<Args>(args)...);
    }

    template <typename T, typename U, typename... Args>
    [[nodiscard]] uany_pmr make_uany_pmr(std::pmr::memory_resource* resource,
                                         std::initializer_list<U> il, Args&&... args) {
        return uany_pmr(std::allocator_arg,
                        std::pmr::polymorphic_allocator<std::byte>(resource),
                        std::in_place_type<T>,
                        il,
                        std::forward<Args>(args)...);
    }

    template <std::size_t InlineSize, typename Allocator>
    inline void swap(basic_uany<InlineSize, Allocator>& lhs,
                     basic_uany<InlineSize, Allocator>& rhs) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }

    template <typename T>
    [[nodiscard]] constexpr const uany_type& uany_type_of() noexcept {
        using U = std::remove_cvref_t<T>;
        return detail::type_id<U>();
    }

    template <typename T>
    [[nodiscard]] const uany_type_info& uany_type_info_of() noexcept {
        using U = std::remove_cvref_t<T>;
        static_assert(std::is_object_v<U>, "uany_type_info_of requires object type");
        return detail::type_info<U>();
    }

    template <typename T>
    [[nodiscard]] const uany_method_info& uany_method_info_of() noexcept {
        using U = std::remove_cvref_t<T>;
        static_assert(std::is_object_v<U>, "uany_method_info_of requires object type");
        return detail::method_info<U>();
    }

    template <typename T>
    [[nodiscard]] const uany_static_method_info& uany_static_method_info_of() noexcept {
        using U = std::remove_cvref_t<T>;
        static_assert(std::is_object_v<U>, "uany_static_method_info_of requires object type");
        return detail::static_method_info<U>();
    }

    template <typename T>
    [[nodiscard]] const uany_constructor_info& uany_constructor_info_of() noexcept {
        using U = std::remove_cvref_t<T>;
        static_assert(std::is_object_v<U>, "uany_constructor_info_of requires object type");
        return detail::constructor_info<U>();
    }

    template <typename T>
    [[nodiscard]] const uany_base_info& uany_base_info_of() noexcept {
        using U = std::remove_cvref_t<T>;
        static_assert(std::is_object_v<U>, "uany_base_info_of requires object type");
        return detail::base_info<U>();
    }

    template <typename T>
    [[nodiscard]] uany_attribute_view uany_type_attributes_of() noexcept {
        using U = std::remove_cvref_t<T>;
        static_assert(std::is_object_v<U>, "uany_type_attributes_of requires object type");
        return detail::type_attributes<U>();
    }

    // 필드 등록 헬퍼.
    template <auto Member>
    constexpr uany_field field(std::string_view name,
                               uany_attribute_view attributes = detail::no_attributes()) noexcept {
        using MemberT = decltype(Member);
        static_assert(std::is_member_object_pointer_v<MemberT>,
                      "unicon::field requires pointer to data member");
        using traits = detail::member_traits<MemberT>;
        using FieldT = std::remove_cvref_t<typename traits::field_type>;
        return uany_field{
            name,
            detail::hash_name(name),
            uany_invalid_offset,
            &uany_type_of<FieldT>(),
            &detail::field_ptr<Member>,
            &detail::field_cptr<Member>,
            attributes
        };
    }

    template <auto Member>
    constexpr uany_field field(std::string_view name,
                               std::size_t offset,
                               uany_attribute_view attributes = detail::no_attributes()) noexcept {
        using MemberT = decltype(Member);
        static_assert(std::is_member_object_pointer_v<MemberT>,
                      "unicon::field requires pointer to data member");
        using traits = detail::member_traits<MemberT>;
        using FieldT = std::remove_cvref_t<typename traits::field_type>;
        using ClassT = typename traits::class_type;
        static_assert(std::is_standard_layout_v<ClassT>,
                      "unicon::field with offset requires standard-layout type");
        return uany_field{
            name,
            detail::hash_name(name),
            offset,
            &uany_type_of<FieldT>(),
            &detail::field_ptr<Member>,
            &detail::field_cptr<Member>,
            attributes
        };
    }

    template <auto Member>
    constexpr uany_field field(uany_attribute_view attributes = detail::no_attributes()) noexcept {
        return field<Member>(detail::member_name<Member>(), attributes);
    }

    template <auto Member, typename Ret, typename ClassT, bool IsVolatile, uany_ref_qualifier Ref, typename... Args>
    inline uany_method make_method_impl(std::string_view name,
                                        detail::type_list<Args...>,
                                        std::false_type,
                                        uany_attribute_view attributes) noexcept {
        uany_method_flags flags = uany_method_flags::none;
        if constexpr (Ref == uany_ref_qualifier::lvalue) {
            flags |= uany_method_flags::is_lvalue;
        } else if constexpr (Ref == uany_ref_qualifier::rvalue) {
            flags |= uany_method_flags::is_rvalue;
        }
        if constexpr (IsVolatile) {
            flags |= uany_method_flags::is_volatile;
        }
        return uany_method{
            name,
            detail::hash_name(name),
            detail::method_signature_id<Ret, Args...>(),
            detail::return_type<Ret>(),
            detail::param_types<Args...>(),
            sizeof...(Args),
            flags,
            &detail::invoke_member<Member, Ret, ClassT, IsVolatile, Ref, Args...>,
            nullptr,
            attributes
        };
    }

    template <auto Member, typename Ret, typename ClassT, bool IsVolatile, uany_ref_qualifier Ref, typename... Args>
    inline uany_method make_method_impl(std::string_view name,
                                        detail::type_list<Args...>,
                                        std::true_type,
                                        uany_attribute_view attributes) noexcept {
        uany_method_flags flags = uany_method_flags::is_const;
        if constexpr (Ref == uany_ref_qualifier::lvalue) {
            flags |= uany_method_flags::is_lvalue;
        } else if constexpr (Ref == uany_ref_qualifier::rvalue) {
            flags |= uany_method_flags::is_rvalue;
        }
        if constexpr (IsVolatile) {
            flags |= uany_method_flags::is_volatile;
        }
        return uany_method{
            name,
            detail::hash_name(name),
            detail::method_signature_id<Ret, Args...>(),
            detail::return_type<Ret>(),
            detail::param_types<Args...>(),
            sizeof...(Args),
            flags,
            nullptr,
            &detail::invoke_member_const<Member, Ret, ClassT, IsVolatile, Ref, Args...>,
            attributes
        };
    }

    template <auto Member>
    // 멤버 함수 등록 헬퍼.
    inline uany_method method(std::string_view name,
                              uany_attribute_view attributes = detail::no_attributes()) noexcept {
        using MemberT = decltype(Member);
        static_assert(std::is_member_function_pointer_v<MemberT>,
                      "unicon::method requires pointer to member function");
        static_assert(detail::is_supported_method<MemberT>::value,
                      "unicon::method requires supported member function type");
        using traits = detail::method_traits<MemberT>;
        using ClassT = typename traits::class_type;
        using Ret = typename traits::return_type;
        return make_method_impl<Member, Ret, ClassT, traits::is_volatile, traits::ref>(
            name,
            typename traits::args{},
            std::bool_constant<traits::is_const>{},
            attributes);
    }

    template <auto Member>
    inline uany_method method(uany_attribute_view attributes = detail::no_attributes()) noexcept {
        return method<Member>(detail::member_name<Member>(), attributes);
    }

    template <auto Function, typename Ret, typename... Args>
    inline uany_static_method make_static_method_impl(
        std::string_view name,
        detail::type_list<Args...>,
        uany_attribute_view attributes) noexcept {
        return uany_static_method{
            name,
            detail::hash_name(name),
            detail::method_signature_id<Ret, Args...>(),
            detail::return_type<Ret>(),
            detail::param_types<Args...>(),
            sizeof...(Args),
            &detail::invoke_function<Function, Ret, Args...>,
            attributes
        };
    }

    template <auto Function>
    // 정적 함수 등록 헬퍼.
    inline uany_static_method static_method(
        std::string_view name,
        uany_attribute_view attributes = detail::no_attributes()) noexcept {
        using Fn = decltype(Function);
        static_assert(std::is_pointer_v<Fn>,
                      "unicon::static_method requires pointer to free/static function");
        using traits = detail::function_traits<Fn>;
        using Ret = typename traits::return_type;
        return make_static_method_impl<Function, Ret>(
            name,
            typename traits::args{},
            attributes);
    }

    template <typename T, typename... Args, std::size_t... I>
    inline void construct_uany_impl(uany& out, void** args,
                                    std::index_sequence<I...>) noexcept {
        out.template emplace<T>(detail::arg_from_ptr<Args>(args[I])...);
    }

    template <typename T, typename... Args>
    inline void construct_uany(void* out_any, void** args) noexcept {
        auto* out = static_cast<uany*>(out_any);
        if (!out) {
            return;
        }
        construct_uany_impl<T, Args...>(*out, args, std::index_sequence_for<Args...>{});
    }

    template <typename T, typename... Args>
    // 생성자 등록 헬퍼.
    inline uany_constructor constructor(
        uany_attribute_view attributes = detail::no_attributes()) noexcept {
        return uany_constructor{
            detail::ctor_signature_id<Args...>(),
            detail::param_types<Args...>(),
            sizeof...(Args),
            &construct_uany<T, Args...>,
            attributes
        };
    }

    template <typename Derived, typename Base>
    // 상속 관계 등록 헬퍼.
    inline uany_base base() noexcept {
        static_assert(std::is_base_of_v<Base, Derived>,
                      "unicon::base requires Base to be a base of Derived");
        return uany_base{
            &uany_reflect(static_cast<Base*>(nullptr)),
            &detail::upcast_base<Derived, Base>,
            &detail::upcast_base_cptr<Derived, Base>
        };
    }

    inline void* field_ptr(const uany_field& field, void* obj) noexcept {
        if (field.offset != uany_invalid_offset) {
            return static_cast<void*>(static_cast<unsigned char*>(obj) + field.offset);
        }
        return field.get_ptr ? field.get_ptr(obj) : nullptr;
    }

    inline const void* field_ptr(const uany_field& field, const void* obj) noexcept {
        if (field.offset != uany_invalid_offset) {
            return static_cast<const void*>(static_cast<const unsigned char*>(obj) + field.offset);
        }
        return field.get_cptr ? field.get_cptr(obj) : nullptr;
    }

    inline const uany_field* field_at(const uany_type_info& info, std::size_t index) noexcept {
        if (!info.fields || index >= info.field_count) {
            return nullptr;
        }
        return &info.fields[index];
    }

    inline const uany_method* method_at(const uany_method_info& info,
                                        std::size_t index) noexcept {
        if (!info.methods || index >= info.method_count) {
            return nullptr;
        }
        return &info.methods[index];
    }

    inline const uany_static_method* static_method_at(const uany_static_method_info& info,
                                                      std::size_t index) noexcept {
        if (!info.methods || index >= info.method_count) {
            return nullptr;
        }
        return &info.methods[index];
    }

    inline const uany_constructor* constructor_at(const uany_constructor_info& info,
                                                  std::size_t index) noexcept {
        if (!info.ctors || index >= info.ctor_count) {
            return nullptr;
        }
        return &info.ctors[index];
    }

    // 이름 기반 필드 탐색(해시 재사용).
    inline const uany_field* find_field_by_hash(const uany_type_info& info,
                                                std::string_view name,
                                                std::uint_fast32_t hash) noexcept {
        if (!info.fields) {
            return nullptr;
        }
        if (info.field_index) {
            std::size_t left = 0;
            std::size_t right = info.field_count;
            while (left < right) {
                const std::size_t mid = left + (right - left) / 2;
                const uany_field& field = info.fields[info.field_index[mid]];
                if (field.name_hash < hash) {
                    left = mid + 1;
                } else {
                    right = mid;
                }
            }
            for (std::size_t i = left; i < info.field_count; ++i) {
                const uany_field& field = info.fields[info.field_index[i]];
                if (field.name_hash != hash) {
                    break;
                }
                if (field.name == name) {
                    return &field;
                }
            }
            return nullptr;
        }
        for (std::size_t i = 0; i < info.field_count; ++i) {
            const uany_field& field = info.fields[i];
            if (field.name_hash == hash && field.name == name) {
                return &field;
            }
        }
        return nullptr;
    }

    inline const uany_field* find_field(const uany_type_info& info,
                                        std::string_view name) noexcept {
        return find_field_by_hash(info, name, detail::hash_name(name));
    }

    inline const uany_field* find_field(const uany_type_info& info,
                                        uany_name_key key) noexcept {
        return find_field_by_hash(info, key.name, key.hash);
    }

    inline bool method_matches(const uany_method& method,
                               const void* signature,
                               uany_method_flags required,
                               uany_method_flags forbidden) noexcept {
        if (signature && method.signature != signature) {
            return false;
        }
        if (!has_all_flags(method.flags, required)) {
            return false;
        }
        if (has_flag(method.flags, forbidden)) {
            return false;
        }
        return true;
    }

    // 이름/시그니처 기반 메서드 탐색(해시 재사용).
    inline const uany_method* find_method_by_hash(const uany_method_info& info,
                                                  std::string_view name,
                                                  std::uint_fast32_t hash,
                                                  const void* signature,
                                                  uany_method_flags required,
                                                  uany_method_flags forbidden) noexcept {
        if (!info.methods) {
            return nullptr;
        }
        if (info.method_index) {
            std::size_t left = 0;
            std::size_t right = info.method_count;
            while (left < right) {
                const std::size_t mid = left + (right - left) / 2;
                const uany_method& method = info.methods[info.method_index[mid]];
                if (method.name_hash < hash) {
                    left = mid + 1;
                } else {
                    right = mid;
                }
            }
            for (std::size_t i = left; i < info.method_count; ++i) {
                const uany_method& method = info.methods[info.method_index[i]];
                if (method.name_hash != hash) {
                    break;
                }
                if (method.name == name &&
                    method_matches(method, signature, required, forbidden)) {
                    return &method;
                }
            }
            return nullptr;
        }
        for (std::size_t i = 0; i < info.method_count; ++i) {
            const uany_method& method = info.methods[i];
            if (method.name_hash == hash && method.name == name &&
                method_matches(method, signature, required, forbidden)) {
                return &method;
            }
        }
        return nullptr;
    }

    inline const uany_method* find_method(const uany_method_info& info,
                                          std::string_view name,
                                          const void* signature,
                                          uany_method_flags required,
                                          uany_method_flags forbidden) noexcept {
        return find_method_by_hash(info,
                                   name,
                                   detail::hash_name(name),
                                   signature,
                                   required,
                                   forbidden);
    }

    inline const uany_method* find_method(const uany_method_info& info,
                                          uany_name_key key,
                                          const void* signature,
                                          uany_method_flags required,
                                          uany_method_flags forbidden) noexcept {
        return find_method_by_hash(info,
                                   key.name,
                                   key.hash,
                                   signature,
                                   required,
                                   forbidden);
    }

    inline const uany_method* find_method(const uany_method_info& info,
                                          std::string_view name) noexcept {
        return find_method(info, name, nullptr, uany_method_flags::none, uany_method_flags::none);
    }

    inline const uany_method* find_method(const uany_method_info& info,
                                          uany_name_key key) noexcept {
        return find_method(info,
                           key,
                           nullptr,
                           uany_method_flags::none,
                           uany_method_flags::none);
    }

    // 후보가 여러 개면 non-const/non-volatile lvalue 메서드를 우선합니다.
    inline int method_preference_score(const uany_method& method) noexcept {
        int score = 0;
        if (!has_flag(method.flags, uany_method_flags::is_rvalue)) {
            score += 4;
        }
        if (!has_flag(method.flags, uany_method_flags::is_const)) {
            score += 2;
        }
        if (!has_flag(method.flags, uany_method_flags::is_volatile)) {
            score += 1;
        }
        return score;
    }

    inline const uany_method* find_method_best_by_hash(const uany_method_info& info,
                                                       std::string_view name,
                                                       std::uint_fast32_t hash,
                                                       const void* signature,
                                                       uany_method_flags required,
                                                       uany_method_flags forbidden) noexcept {
        if (!info.methods) {
            return nullptr;
        }
        const uany_method* best = nullptr;
        int best_score = -1;
        auto consider = [&](const uany_method& method) noexcept {
            if (method.name_hash != hash) {
                return;
            }
            if (method.name != name) {
                return;
            }
            if (!method_matches(method, signature, required, forbidden)) {
                return;
            }
            const int score = method_preference_score(method);
            if (!best || score > best_score) {
                best = &method;
                best_score = score;
            }
        };
        if (info.method_index) {
            std::size_t left = 0;
            std::size_t right = info.method_count;
            while (left < right) {
                const std::size_t mid = left + (right - left) / 2;
                const uany_method& method = info.methods[info.method_index[mid]];
                if (method.name_hash < hash) {
                    left = mid + 1;
                } else {
                    right = mid;
                }
            }
            for (std::size_t i = left; i < info.method_count; ++i) {
                const uany_method& method = info.methods[info.method_index[i]];
                if (method.name_hash != hash) {
                    break;
                }
                consider(method);
            }
            return best;
        }
        for (std::size_t i = 0; i < info.method_count; ++i) {
            consider(info.methods[i]);
        }
        return best;
    }

    inline const uany_static_method* find_static_method_by_hash(
        const uany_static_method_info& info,
        std::string_view name,
        std::uint_fast32_t hash,
        const void* signature) noexcept {
        if (!info.methods) {
            return nullptr;
        }
        if (info.method_index) {
            std::size_t left = 0;
            std::size_t right = info.method_count;
            while (left < right) {
                const std::size_t mid = left + (right - left) / 2;
                const uany_static_method& method = info.methods[info.method_index[mid]];
                if (method.name_hash < hash) {
                    left = mid + 1;
                } else {
                    right = mid;
                }
            }
            for (std::size_t i = left; i < info.method_count; ++i) {
                const uany_static_method& method = info.methods[info.method_index[i]];
                if (method.name_hash != hash) {
                    break;
                }
                if (method.name == name &&
                    (!signature || method.signature == signature)) {
                    return &method;
                }
            }
            return nullptr;
        }
        for (std::size_t i = 0; i < info.method_count; ++i) {
            const uany_static_method& method = info.methods[i];
            if (method.name_hash == hash && method.name == name &&
                (!signature || method.signature == signature)) {
                return &method;
            }
        }
        return nullptr;
    }

    inline const uany_static_method* find_static_method(const uany_static_method_info& info,
                                                        std::string_view name,
                                                        const void* signature) noexcept {
        return find_static_method_by_hash(info,
                                          name,
                                          detail::hash_name(name),
                                          signature);
    }

    inline const uany_static_method* find_static_method(const uany_static_method_info& info,
                                                        uany_name_key key,
                                                        const void* signature) noexcept {
        return find_static_method_by_hash(info, key.name, key.hash, signature);
    }

    inline const uany_constructor* find_constructor(const uany_constructor_info& info,
                                                    const void* signature) noexcept {
        if (!info.ctors || !signature) {
            return nullptr;
        }
        if (info.ctor_index) {
            std::size_t left = 0;
            std::size_t right = info.ctor_count;
            while (left < right) {
                const std::size_t mid = left + (right - left) / 2;
                const uany_constructor& ctor = info.ctors[info.ctor_index[mid]];
                if (ctor.signature < signature) {
                    left = mid + 1;
                } else {
                    right = mid;
                }
            }
            if (left < info.ctor_count) {
                const uany_constructor& ctor = info.ctors[info.ctor_index[left]];
                if (ctor.signature == signature) {
                    return &ctor;
                }
            }
            return nullptr;
        }
        for (std::size_t i = 0; i < info.ctor_count; ++i) {
            const uany_constructor& ctor = info.ctors[i];
            if (ctor.signature == signature) {
                return &ctor;
            }
        }
        return nullptr;
    }

    inline uany_field_access find_field_access(const uany_type_info& info,
                                               void* obj,
                                               std::string_view name,
                                               std::uint_fast32_t hash) noexcept {
        if (!info.bases || !info.bases->bases || info.bases->base_count == 0) {
            if (const auto* field = find_field_by_hash(info, name, hash)) {
                return uany_field_access{field, obj, obj};
            }
            return {};
        }
        const auto& cache = detail::get_flat_field_cache(info);
        if (cache.entries.empty()) {
            return {};
        }
        std::size_t left = 0;
        std::size_t right = cache.index.size();
        while (left < right) {
            const std::size_t mid = left + (right - left) / 2;
            const auto& entry = cache.entries[cache.index[mid]];
            if (entry.name_hash < hash) {
                left = mid + 1;
            } else {
                right = mid;
            }
        }
        for (std::size_t i = left; i < cache.index.size(); ++i) {
            const auto& entry = cache.entries[cache.index[i]];
            if (entry.name_hash != hash) {
                break;
            }
            if (entry.name != name) {
                continue;
            }
            void* base_ptr = detail::apply_chain(obj,
                                                 cache.chains,
                                                 entry.chain_offset,
                                                 entry.chain_length);
            if (!base_ptr) {
                continue;
            }
            return uany_field_access{entry.field, base_ptr, base_ptr};
        }
        return {};
    }

    inline uany_field_access find_field_access(const uany_type_info& info,
                                               const void* obj,
                                               std::string_view name,
                                               std::uint_fast32_t hash) noexcept {
        if (!info.bases || !info.bases->bases || info.bases->base_count == 0) {
            if (const auto* field = find_field_by_hash(info, name, hash)) {
                return uany_field_access{field, nullptr, obj};
            }
            return {};
        }
        const auto& cache = detail::get_flat_field_cache(info);
        if (cache.entries.empty()) {
            return {};
        }
        std::size_t left = 0;
        std::size_t right = cache.index.size();
        while (left < right) {
            const std::size_t mid = left + (right - left) / 2;
            const auto& entry = cache.entries[cache.index[mid]];
            if (entry.name_hash < hash) {
                left = mid + 1;
            } else {
                right = mid;
            }
        }
        for (std::size_t i = left; i < cache.index.size(); ++i) {
            const auto& entry = cache.entries[cache.index[i]];
            if (entry.name_hash != hash) {
                break;
            }
            if (entry.name != name) {
                continue;
            }
            const void* base_ptr = detail::apply_chain(obj,
                                                       cache.chains,
                                                       entry.chain_offset,
                                                       entry.chain_length);
            if (!base_ptr) {
                continue;
            }
            return uany_field_access{entry.field, nullptr, base_ptr};
        }
        return {};
    }

    inline uany_field_access find_field_access(const uany_type_info& info,
                                               void* obj,
                                               std::string_view name) noexcept {
        return find_field_access(info, obj, name, detail::hash_name(name));
    }

    inline uany_field_access find_field_access(const uany_type_info& info,
                                               void* obj,
                                               uany_name_key key) noexcept {
        return find_field_access(info, obj, key.name, key.hash);
    }

    inline uany_field_access find_field_access(const uany_type_info& info,
                                               const void* obj,
                                               std::string_view name) noexcept {
        return find_field_access(info, obj, name, detail::hash_name(name));
    }

    inline uany_field_access find_field_access(const uany_type_info& info,
                                               const void* obj,
                                               uany_name_key key) noexcept {
        return find_field_access(info, obj, key.name, key.hash);
    }

    inline uany_method_access find_method_access(const uany_type_info& info,
                                                 void* obj,
                                                 std::string_view name,
                                                 std::uint_fast32_t hash,
                                                 const void* signature,
                                                 uany_method_flags required,
                                                 uany_method_flags forbidden) noexcept {
        if (!info.bases || !info.bases->bases || info.bases->base_count == 0) {
            if (info.methods) {
                if (const auto* method = find_method_by_hash(*info.methods,
                                                             name,
                                                             hash,
                                                             signature,
                                                             required,
                                                             forbidden)) {
                    return uany_method_access{method, obj, obj};
                }
            }
            return {};
        }
        const auto& cache = detail::get_flat_method_cache(info);
        if (cache.entries.empty()) {
            return {};
        }
        std::size_t left = 0;
        std::size_t right = cache.index.size();
        while (left < right) {
            const std::size_t mid = left + (right - left) / 2;
            const auto& entry = cache.entries[cache.index[mid]];
            if (entry.name_hash < hash) {
                left = mid + 1;
            } else {
                right = mid;
            }
        }
        for (std::size_t i = left; i < cache.index.size(); ++i) {
            const auto& entry = cache.entries[cache.index[i]];
            if (entry.name_hash != hash) {
                break;
            }
            if (entry.name != name) {
                continue;
            }
            if (!method_matches(*entry.method, signature, required, forbidden)) {
                continue;
            }
            void* base_ptr = detail::apply_chain(obj,
                                                 cache.chains,
                                                 entry.chain_offset,
                                                 entry.chain_length);
            if (!base_ptr) {
                continue;
            }
            return uany_method_access{entry.method, base_ptr, base_ptr};
        }
        return {};
    }

    inline uany_method_access find_method_access(const uany_type_info& info,
                                                 const void* obj,
                                                 std::string_view name,
                                                 std::uint_fast32_t hash,
                                                 const void* signature,
                                                 uany_method_flags required,
                                                 uany_method_flags forbidden) noexcept {
        if (!info.bases || !info.bases->bases || info.bases->base_count == 0) {
            if (info.methods) {
                if (const auto* method = find_method_by_hash(*info.methods,
                                                             name,
                                                             hash,
                                                             signature,
                                                             required,
                                                             forbidden)) {
                    return uany_method_access{method, nullptr, obj};
                }
            }
            return {};
        }
        const auto& cache = detail::get_flat_method_cache(info);
        if (cache.entries.empty()) {
            return {};
        }
        std::size_t left = 0;
        std::size_t right = cache.index.size();
        while (left < right) {
            const std::size_t mid = left + (right - left) / 2;
            const auto& entry = cache.entries[cache.index[mid]];
            if (entry.name_hash < hash) {
                left = mid + 1;
            } else {
                right = mid;
            }
        }
        for (std::size_t i = left; i < cache.index.size(); ++i) {
            const auto& entry = cache.entries[cache.index[i]];
            if (entry.name_hash != hash) {
                break;
            }
            if (entry.name != name) {
                continue;
            }
            if (!method_matches(*entry.method, signature, required, forbidden)) {
                continue;
            }
            const void* base_ptr = detail::apply_chain(obj,
                                                       cache.chains,
                                                       entry.chain_offset,
                                                       entry.chain_length);
            if (!base_ptr) {
                continue;
            }
            return uany_method_access{entry.method, nullptr, base_ptr};
        }
        return {};
    }

    inline uany_method_access find_method_access(const uany_type_info& info,
                                                 void* obj,
                                                 std::string_view name,
                                                 const void* signature,
                                                 uany_method_flags required,
                                                 uany_method_flags forbidden) noexcept {
        return find_method_access(info,
                                  obj,
                                  name,
                                  detail::hash_name(name),
                                  signature,
                                  required,
                                  forbidden);
    }

    inline uany_method_access find_method_access(const uany_type_info& info,
                                                 void* obj,
                                                 uany_name_key key,
                                                 const void* signature,
                                                 uany_method_flags required,
                                                 uany_method_flags forbidden) noexcept {
        return find_method_access(info,
                                  obj,
                                  key.name,
                                  key.hash,
                                  signature,
                                  required,
                                  forbidden);
    }

    inline uany_method_access find_method_access(const uany_type_info& info,
                                                 const void* obj,
                                                 std::string_view name,
                                                 const void* signature,
                                                 uany_method_flags required,
                                                 uany_method_flags forbidden) noexcept {
        return find_method_access(info,
                                  obj,
                                  name,
                                  detail::hash_name(name),
                                  signature,
                                  required,
                                  forbidden);
    }

    inline uany_method_access find_method_access(const uany_type_info& info,
                                                 const void* obj,
                                                 uany_name_key key,
                                                 const void* signature,
                                                 uany_method_flags required,
                                                 uany_method_flags forbidden) noexcept {
        return find_method_access(info,
                                  obj,
                                  key.name,
                                  key.hash,
                                  signature,
                                  required,
                                  forbidden);
    }

    // 한 번의 탐색으로 가장 적합한 오버로드를 선택합니다.
    inline uany_method_access find_method_access_best(const uany_type_info& info,
                                                      void* obj,
                                                      std::string_view name,
                                                      std::uint_fast32_t hash,
                                                      const void* signature) noexcept {
        if (!info.bases || !info.bases->bases || info.bases->base_count == 0) {
            if (info.methods) {
                if (const auto* method = find_method_best_by_hash(*info.methods,
                                                                  name,
                                                                  hash,
                                                                  signature,
                                                                  uany_method_flags::none,
                                                                  uany_method_flags::none)) {
                    return uany_method_access{method, obj, obj};
                }
            }
            return {};
        }
        const auto& cache = detail::get_flat_method_cache(info);
        if (cache.entries.empty()) {
            return {};
        }
        const uany_method* best_method = nullptr;
        const detail::flat_method_entry* best_entry = nullptr;
        int best_score = -1;
        std::size_t left = 0;
        std::size_t right = cache.index.size();
        while (left < right) {
            const std::size_t mid = left + (right - left) / 2;
            const auto& entry = cache.entries[cache.index[mid]];
            if (entry.name_hash < hash) {
                left = mid + 1;
            } else {
                right = mid;
            }
        }
        for (std::size_t i = left; i < cache.index.size(); ++i) {
            const auto& entry = cache.entries[cache.index[i]];
            if (entry.name_hash != hash) {
                break;
            }
            if (entry.name != name) {
                continue;
            }
            if (!method_matches(*entry.method,
                                signature,
                                uany_method_flags::none,
                                uany_method_flags::none)) {
                continue;
            }
            const int score = method_preference_score(*entry.method);
            if (!best_method || score > best_score) {
                best_method = entry.method;
                best_entry = std::addressof(entry);
                best_score = score;
            }
        }
        if (!best_method || !best_entry) {
            return {};
        }
        void* base_ptr = detail::apply_chain(obj,
                                             cache.chains,
                                             best_entry->chain_offset,
                                             best_entry->chain_length);
        if (!base_ptr) {
            return {};
        }
        return uany_method_access{best_method, base_ptr, base_ptr};
    }

    inline uany_method_access find_method_access_best(const uany_type_info& info,
                                                      void* obj,
                                                      std::string_view name,
                                                      const void* signature) noexcept {
        return find_method_access_best(info,
                                       obj,
                                       name,
                                       detail::hash_name(name),
                                       signature);
    }

    inline uany_method_access find_method_access_best(const uany_type_info& info,
                                                      void* obj,
                                                      uany_name_key key,
                                                      const void* signature) noexcept {
        return find_method_access_best(info,
                                       obj,
                                       key.name,
                                       key.hash,
                                       signature);
    }

    inline const uany_method* find_method_in_type(const uany_type_info& info,
                                                  std::string_view name,
                                                  std::uint_fast32_t hash,
                                                  const void* signature,
                                                  uany_method_flags required,
                                                  uany_method_flags forbidden) noexcept {
        if (info.methods) {
            if (const auto* method = find_method_by_hash(*info.methods,
                                                         name,
                                                         hash,
                                                         signature,
                                                         required,
                                                         forbidden)) {
                return method;
            }
        }
        if (info.bases && info.bases->bases) {
            for (std::size_t i = 0; i < info.bases->base_count; ++i) {
                const uany_base& base = info.bases->bases[i];
                if (!base.info) {
                    continue;
                }
                if (const auto* method = find_method_in_type(*base.info,
                                                             name,
                                                             hash,
                                                             signature,
                                                             required,
                                                             forbidden)) {
                    return method;
                }
            }
        }
        return nullptr;
    }

    inline const uany_method* find_method_in_type(const uany_type_info& info,
                                                  std::string_view name,
                                                  const void* signature,
                                                  uany_method_flags required,
                                                  uany_method_flags forbidden) noexcept {
        return find_method_in_type(info,
                                   name,
                                   detail::hash_name(name),
                                   signature,
                                   required,
                                   forbidden);
    }

    inline const uany_method* find_method_in_type(const uany_type_info& info,
                                                  uany_name_key key,
                                                  const void* signature,
                                                  uany_method_flags required,
                                                  uany_method_flags forbidden) noexcept {
        return find_method_in_type(info,
                                   key.name,
                                   key.hash,
                                   signature,
                                   required,
                                   forbidden);
    }

    inline const uany_static_method* find_static_method_in_type(const uany_type_info& info,
                                                                std::string_view name,
                                                                std::uint_fast32_t hash,
                                                                const void* signature) noexcept {
        if (info.static_methods) {
            if (const auto* method = find_static_method_by_hash(*info.static_methods,
                                                                name,
                                                                hash,
                                                                signature)) {
                return method;
            }
        }
        if (info.bases && info.bases->bases) {
            for (std::size_t i = 0; i < info.bases->base_count; ++i) {
                const uany_base& base = info.bases->bases[i];
                if (!base.info) {
                    continue;
                }
                if (const auto* method = find_static_method_in_type(*base.info,
                                                                    name,
                                                                    hash,
                                                                    signature)) {
                    return method;
                }
            }
        }
        return nullptr;
    }

    inline const uany_static_method* find_static_method_in_type(const uany_type_info& info,
                                                                std::string_view name,
                                                                const void* signature) noexcept {
        return find_static_method_in_type(info,
                                          name,
                                          detail::hash_name(name),
                                          signature);
    }

    inline const uany_static_method* find_static_method_in_type(const uany_type_info& info,
                                                                uany_name_key key,
                                                                const void* signature) noexcept {
        return find_static_method_in_type(info, key.name, key.hash, signature);
    }

    [[noreturn]] inline void uany_abort(std::string_view message = {}) noexcept {
        if (!message.empty()) {
            std::cerr << "unicon::uany abort: " << message << "\n";
        }
        std::abort();
    }

    template <typename Obj, typename FieldT, std::size_t InlineSize, typename Allocator>
    FieldT& set_field_ref(basic_uany<InlineSize, Allocator>& value,
                          std::string_view name) noexcept {
        auto* obj = uany_cast<Obj>(&value);
        if (!obj) {
            uany_abort("set_field_ref: type mismatch");
        }
        const auto* info = value.type_info();
        if (!info) {
            uany_abort("set_field_ref: missing type_info");
        }
        const auto access = find_field_access(*info, obj, name);
        if (!access.field || access.field->type != &uany_type_of<FieldT>()) {
            uany_abort("set_field_ref: field not found or type mismatch");
        }
        auto* ptr = static_cast<FieldT*>(field_ptr(*access.field, access.obj));
        if (!ptr) {
            uany_abort("set_field_ref: null field pointer");
        }
        return *ptr;
    }

    template <typename Obj, typename FieldT, std::size_t InlineSize, typename Allocator>
    FieldT& set_field_ref(basic_uany<InlineSize, Allocator>& value,
                          uany_name_key key) noexcept {
        auto* obj = uany_cast<Obj>(&value);
        if (!obj) {
            uany_abort("set_field_ref: type mismatch");
        }
        const auto* info = value.type_info();
        if (!info) {
            uany_abort("set_field_ref: missing type_info");
        }
        const auto access = find_field_access(*info, obj, key);
        if (!access.field || access.field->type != &uany_type_of<FieldT>()) {
            uany_abort("set_field_ref: field not found or type mismatch");
        }
        auto* ptr = static_cast<FieldT*>(field_ptr(*access.field, access.obj));
        if (!ptr) {
            uany_abort("set_field_ref: null field pointer");
        }
        return *ptr;
    }

    template <typename Obj, typename FieldT, std::size_t InlineSize, typename Allocator>
    const FieldT& set_field_ref(const basic_uany<InlineSize, Allocator>& value,
                                std::string_view name) noexcept {
        auto* obj = uany_cast<Obj>(&value);
        if (!obj) {
            uany_abort("set_field_ref: type mismatch");
        }
        const auto* info = value.type_info();
        if (!info) {
            uany_abort("set_field_ref: missing type_info");
        }
        const auto access = find_field_access(*info, obj, name);
        if (!access.field || access.field->type != &uany_type_of<FieldT>()) {
            uany_abort("set_field_ref: field not found or type mismatch");
        }
        auto* ptr = static_cast<const FieldT*>(field_ptr(*access.field, access.cobj));
        if (!ptr) {
            uany_abort("set_field_ref: null field pointer");
        }
        return *ptr;
    }

    template <typename Obj, typename FieldT, std::size_t InlineSize, typename Allocator>
    const FieldT& set_field_ref(const basic_uany<InlineSize, Allocator>& value,
                                uany_name_key key) noexcept {
        auto* obj = uany_cast<Obj>(&value);
        if (!obj) {
            uany_abort("set_field_ref: type mismatch");
        }
        const auto* info = value.type_info();
        if (!info) {
            uany_abort("set_field_ref: missing type_info");
        }
        const auto access = find_field_access(*info, obj, key);
        if (!access.field || access.field->type != &uany_type_of<FieldT>()) {
            uany_abort("set_field_ref: field not found or type mismatch");
        }
        auto* ptr = static_cast<const FieldT*>(field_ptr(*access.field, access.cobj));
        if (!ptr) {
            uany_abort("set_field_ref: null field pointer");
        }
        return *ptr;
    }

    template <typename Obj, typename FieldT, std::size_t InlineSize, typename Allocator>
    bool set_field(basic_uany<InlineSize, Allocator>& value,
                   std::string_view name,
                   FieldT&& new_value) noexcept {
        using U = std::remove_cvref_t<FieldT>;
        auto* obj = uany_cast<Obj>(&value);
        if (!obj) {
            return false;
        }
        const auto* info = value.type_info();
        if (!info) {
            return false;
        }
        const auto access = find_field_access(*info, obj, name);
        if (!access.field || access.field->type != &uany_type_of<U>()) {
            return false;
        }
        auto* ptr = static_cast<U*>(field_ptr(*access.field, access.obj));
        if (!ptr) {
            return false;
        }
        *ptr = std::forward<FieldT>(new_value);
        return true;
    }

    template <typename Obj, typename FieldT, std::size_t InlineSize, typename Allocator>
    bool set_field(basic_uany<InlineSize, Allocator>& value,
                   uany_name_key key,
                   FieldT&& new_value) noexcept {
        using U = std::remove_cvref_t<FieldT>;
        auto* obj = uany_cast<Obj>(&value);
        if (!obj) {
            return false;
        }
        const auto* info = value.type_info();
        if (!info) {
            return false;
        }
        const auto access = find_field_access(*info, obj, key);
        if (!access.field || access.field->type != &uany_type_of<U>()) {
            return false;
        }
        auto* ptr = static_cast<U*>(field_ptr(*access.field, access.obj));
        if (!ptr) {
            return false;
        }
        *ptr = std::forward<FieldT>(new_value);
        return true;
    }

    template <typename Obj>
    [[nodiscard]] inline const uany_method* find_method_handle(std::string_view name) noexcept {
        const auto& info = uany_type_info_of<Obj>();
        return find_method_in_type(info,
                                   name,
                                   nullptr,
                                   uany_method_flags::none,
                                   uany_method_flags::none);
    }

    template <typename Obj>
    [[nodiscard]] inline const uany_method* find_method_handle(uany_name_key key) noexcept {
        const auto& info = uany_type_info_of<Obj>();
        return find_method_in_type(info,
                                   key,
                                   nullptr,
                                   uany_method_flags::none,
                                   uany_method_flags::none);
    }

    template <typename Obj, typename Ret, typename... Args>
    [[nodiscard]] inline const uany_method* find_method_handle(std::string_view name) noexcept {
        const auto& info = uany_type_info_of<Obj>();
        return find_method_in_type(info,
                                   name,
                                   detail::method_signature_id<Ret, Args...>(),
                                   uany_method_flags::none,
                                   uany_method_flags::none);
    }

    template <typename Obj, typename Ret, typename... Args>
    [[nodiscard]] inline const uany_method* find_method_handle(uany_name_key key) noexcept {
        const auto& info = uany_type_info_of<Obj>();
        return find_method_in_type(info,
                                   key,
                                   detail::method_signature_id<Ret, Args...>(),
                                   uany_method_flags::none,
                                   uany_method_flags::none);
    }

    template <auto Member, std::size_t InlineSize, typename Allocator, typename... Args>
    decltype(auto) invoke_method_ptr(basic_uany<InlineSize, Allocator>& value, Args&&... args) {
        using MemberT = decltype(Member);
        static_assert(std::is_member_function_pointer_v<MemberT>,
                      "invoke_method_ptr requires pointer to member function");
        static_assert(detail::is_supported_method<MemberT>::value,
                      "invoke_method_ptr requires supported member function type");
        using traits = detail::method_traits<MemberT>;
        using ClassT = typename traits::class_type;
        auto* obj = uany_cast<ClassT>(&value);
        if (!obj) {
            uany_abort("invoke_method_ptr: type mismatch");
        }
        if constexpr (traits::is_const) {
            auto* cobj = static_cast<const ClassT*>(obj);
            return (detail::ref_qualify_const<ClassT, traits::is_volatile, traits::ref>(cobj).*Member)(
                std::forward<Args>(args)...);
        } else {
            return (detail::ref_qualify<ClassT, traits::is_volatile, traits::ref>(obj).*Member)(
                std::forward<Args>(args)...);
        }
    }

    template <auto Member, std::size_t InlineSize, typename Allocator, typename... Args>
    decltype(auto) invoke_method_ptr(const basic_uany<InlineSize, Allocator>& value,
                                     Args&&... args) {
        using MemberT = decltype(Member);
        static_assert(std::is_member_function_pointer_v<MemberT>,
                      "invoke_method_ptr requires pointer to member function");
        static_assert(detail::is_supported_method<MemberT>::value,
                      "invoke_method_ptr requires supported member function type");
        using traits = detail::method_traits<MemberT>;
        static_assert(traits::is_const,
                      "invoke_method_ptr: const uany requires const member function");
        using ClassT = typename traits::class_type;
        auto* obj = uany_cast<const ClassT>(&value);
        if (!obj) {
            uany_abort("invoke_method_ptr: type mismatch");
        }
        return (detail::ref_qualify_const<ClassT, traits::is_volatile, traits::ref>(obj).*Member)(
            std::forward<Args>(args)...);
    }

    template <typename Obj, typename Ret, typename... Args, std::size_t InlineSize, typename Allocator>
    Ret invoke_method_handle(basic_uany<InlineSize, Allocator>& value,
                             const uany_method* method,
                             Args&&... args) {
        static_assert(!std::is_reference_v<Ret>,
                      "invoke_method_handle does not support reference return");
        auto* obj = uany_cast<Obj>(&value);
        if (!obj) {
            uany_abort("invoke_method_handle: type mismatch");
        }
        if (!method) {
            uany_abort("invoke_method_handle: null method");
        }
        std::array<void*, sizeof...(Args)> arg_ptrs = {
            const_cast<void*>(static_cast<const void*>(std::addressof(args)))...
        };
        if (method->signature != detail::method_signature_id<Ret, Args...>()) {
            uany_abort("invoke_method_handle: signature mismatch");
        }
        if (method->invoke_mut) {
            if constexpr (std::is_void_v<Ret>) {
                method->invoke_mut(obj, nullptr, arg_ptrs.data());
                return;
            } else {
                Ret result{};
                method->invoke_mut(obj, std::addressof(result), arg_ptrs.data());
                return result;
            }
        }
        if (method->invoke_const) {
            if constexpr (std::is_void_v<Ret>) {
                method->invoke_const(obj, nullptr, arg_ptrs.data());
                return;
            } else {
                Ret result{};
                method->invoke_const(obj, std::addressof(result), arg_ptrs.data());
                return result;
            }
        }
        uany_abort("invoke_method_handle: invalid method metadata");
    }

    template <typename Obj, typename Ret, typename... Args, std::size_t InlineSize, typename Allocator>
    Ret invoke_method_handle(const basic_uany<InlineSize, Allocator>& value,
                             const uany_method* method,
                             Args&&... args) {
        static_assert(!std::is_reference_v<Ret>,
                      "invoke_method_handle does not support reference return");
        using U = std::remove_cvref_t<Obj>;
        auto* obj = uany_cast<const U>(&value);
        if (!obj) {
            uany_abort("invoke_method_handle: type mismatch");
        }
        if (!method) {
            uany_abort("invoke_method_handle: null method");
        }
        if (!method->invoke_const || !has_flag(method->flags, uany_method_flags::is_const)) {
            uany_abort("invoke_method_handle: const method required");
        }
        if (method->signature != detail::method_signature_id<Ret, Args...>()) {
            uany_abort("invoke_method_handle: signature mismatch");
        }
        std::array<void*, sizeof...(Args)> arg_ptrs = {
            const_cast<void*>(static_cast<const void*>(std::addressof(args)))...
        };
        if constexpr (std::is_void_v<Ret>) {
            method->invoke_const(obj, nullptr, arg_ptrs.data());
            return;
        } else {
            Ret result{};
            method->invoke_const(obj, std::addressof(result), arg_ptrs.data());
            return result;
        }
    }

    template <typename Obj, typename Ret, typename... Args, std::size_t InlineSize, typename Allocator>
    Ret invoke_method_handle_unchecked(basic_uany<InlineSize, Allocator>& value,
                                       const uany_method* method,
                                       Args&&... args) {
        static_assert(!std::is_reference_v<Ret>,
                      "invoke_method_handle_unchecked does not support reference return");
        auto* obj = uany_cast<Obj>(&value);
        if (!obj) {
            uany_abort("invoke_method_handle_unchecked: type mismatch");
        }
        std::array<void*, sizeof...(Args)> arg_ptrs = {
            const_cast<void*>(static_cast<const void*>(std::addressof(args)))...
        };
        if (method->invoke_mut) {
            if constexpr (std::is_void_v<Ret>) {
                method->invoke_mut(obj, nullptr, arg_ptrs.data());
                return;
            } else {
                Ret result{};
                method->invoke_mut(obj, std::addressof(result), arg_ptrs.data());
                return result;
            }
        }
        if constexpr (std::is_void_v<Ret>) {
            method->invoke_const(obj, nullptr, arg_ptrs.data());
            return;
        } else {
            Ret result{};
            method->invoke_const(obj, std::addressof(result), arg_ptrs.data());
            return result;
        }
    }

    template <typename Obj, typename Ret, typename... Args, std::size_t InlineSize, typename Allocator>
    Ret invoke_method_handle_unchecked(const basic_uany<InlineSize, Allocator>& value,
                                       const uany_method* method,
                                       Args&&... args) {
        static_assert(!std::is_reference_v<Ret>,
                      "invoke_method_handle_unchecked does not support reference return");
        using U = std::remove_cvref_t<Obj>;
        auto* obj = uany_cast<const U>(&value);
        if (!obj) {
            uany_abort("invoke_method_handle_unchecked: type mismatch");
        }
        std::array<void*, sizeof...(Args)> arg_ptrs = {
            const_cast<void*>(static_cast<const void*>(std::addressof(args)))...
        };
        if constexpr (std::is_void_v<Ret>) {
            method->invoke_const(obj, nullptr, arg_ptrs.data());
            return;
        } else {
            Ret result{};
            method->invoke_const(obj, std::addressof(result), arg_ptrs.data());
            return result;
        }
    }

    // 이름 기반 메서드 호출(가변 인자).
    template <typename Obj, typename Ret, typename... Args, std::size_t InlineSize, typename Allocator>
    Ret invoke_method(basic_uany<InlineSize, Allocator>& value,
                      std::string_view name,
                      Args&&... args) {
        static_assert(!std::is_reference_v<Ret>, "invoke_method does not support reference return");
        auto* obj = uany_cast<Obj>(&value);
        if (!obj) {
            uany_abort("invoke_method: type mismatch");
        }
        const auto* info = value.type_info();
        if (!info) {
            uany_abort("invoke_method: missing type_info");
        }
        const void* signature = detail::method_signature_id<Ret, Args...>();
        // 베이스 탐색 중 해시 재계산을 피하기 위해 재사용합니다.
        const std::uint_fast32_t hash = detail::hash_name(name);
        auto access = find_method_access_best(*info, obj, name, hash, signature);
        if (!access.method) {
            uany_abort("invoke_method: method not found");
        }
        std::array<void*, sizeof...(Args)> arg_ptrs = {
            const_cast<void*>(static_cast<const void*>(std::addressof(args)))...
        };
        if (access.method->invoke_mut) {
            if constexpr (std::is_void_v<Ret>) {
                access.method->invoke_mut(access.obj, nullptr, arg_ptrs.data());
                return;
            } else {
                Ret result{};
                access.method->invoke_mut(access.obj, std::addressof(result), arg_ptrs.data());
                return result;
            }
        }
        if (access.method->invoke_const) {
            if constexpr (std::is_void_v<Ret>) {
                access.method->invoke_const(access.cobj, nullptr, arg_ptrs.data());
                return;
            } else {
                Ret result{};
                access.method->invoke_const(access.cobj, std::addressof(result), arg_ptrs.data());
                return result;
            }
        }
        uany_abort("invoke_method: invalid method metadata");
    }

    template <typename Obj, typename Ret, typename... Args, std::size_t InlineSize, typename Allocator>
    Ret invoke_method(basic_uany<InlineSize, Allocator>& value,
                      uany_name_key key,
                      Args&&... args) {
        static_assert(!std::is_reference_v<Ret>, "invoke_method does not support reference return");
        auto* obj = uany_cast<Obj>(&value);
        if (!obj) {
            uany_abort("invoke_method: type mismatch");
        }
        const auto* info = value.type_info();
        if (!info) {
            uany_abort("invoke_method: missing type_info");
        }
        const void* signature = detail::method_signature_id<Ret, Args...>();
        auto access = find_method_access_best(*info, obj, key, signature);
        if (!access.method) {
            uany_abort("invoke_method: method not found");
        }
        std::array<void*, sizeof...(Args)> arg_ptrs = {
            const_cast<void*>(static_cast<const void*>(std::addressof(args)))...
        };
        if (access.method->invoke_mut) {
            if constexpr (std::is_void_v<Ret>) {
                access.method->invoke_mut(access.obj, nullptr, arg_ptrs.data());
                return;
            } else {
                Ret result{};
                access.method->invoke_mut(access.obj, std::addressof(result), arg_ptrs.data());
                return result;
            }
        }
        if (access.method->invoke_const) {
            if constexpr (std::is_void_v<Ret>) {
                access.method->invoke_const(access.cobj, nullptr, arg_ptrs.data());
                return;
            } else {
                Ret result{};
                access.method->invoke_const(access.cobj, std::addressof(result), arg_ptrs.data());
                return result;
            }
        }
        uany_abort("invoke_method: invalid method metadata");
    }

    template <typename Obj, typename Ret, typename... Args, std::size_t InlineSize, typename Allocator>
    Ret invoke_method(const basic_uany<InlineSize, Allocator>& value,
                      std::string_view name,
                      Args&&... args) {
        static_assert(!std::is_reference_v<Ret>, "invoke_method does not support reference return");
        auto* obj = uany_cast<Obj>(&value);
        if (!obj) {
            uany_abort("invoke_method: type mismatch");
        }
        const auto* info = value.type_info();
        if (!info) {
            uany_abort("invoke_method: missing type_info");
        }
        const void* signature = detail::method_signature_id<Ret, Args...>();
        auto access = find_method_access(*info,
                                         obj,
                                         name,
                                         signature,
                                         uany_method_flags::is_const,
                                         uany_method_flags::is_rvalue);
        if (!access.method || !access.method->invoke_const) {
            uany_abort("invoke_method: const method not found");
        }
        std::array<void*, sizeof...(Args)> arg_ptrs = {
            const_cast<void*>(static_cast<const void*>(std::addressof(args)))...
        };
        if constexpr (std::is_void_v<Ret>) {
            access.method->invoke_const(access.cobj, nullptr, arg_ptrs.data());
            return;
        } else {
            Ret result{};
            access.method->invoke_const(access.cobj, std::addressof(result), arg_ptrs.data());
            return result;
        }
    }

    template <typename Obj, typename Ret, typename... Args, std::size_t InlineSize, typename Allocator>
    Ret invoke_method(const basic_uany<InlineSize, Allocator>& value,
                      uany_name_key key,
                      Args&&... args) {
        static_assert(!std::is_reference_v<Ret>, "invoke_method does not support reference return");
        auto* obj = uany_cast<Obj>(&value);
        if (!obj) {
            uany_abort("invoke_method: type mismatch");
        }
        const auto* info = value.type_info();
        if (!info) {
            uany_abort("invoke_method: missing type_info");
        }
        const void* signature = detail::method_signature_id<Ret, Args...>();
        auto access = find_method_access(*info,
                                         obj,
                                         key,
                                         signature,
                                         uany_method_flags::is_const,
                                         uany_method_flags::is_rvalue);
        if (!access.method || !access.method->invoke_const) {
            uany_abort("invoke_method: const method not found");
        }
        std::array<void*, sizeof...(Args)> arg_ptrs = {
            const_cast<void*>(static_cast<const void*>(std::addressof(args)))...
        };
        if constexpr (std::is_void_v<Ret>) {
            access.method->invoke_const(access.cobj, nullptr, arg_ptrs.data());
            return;
        } else {
            Ret result{};
            access.method->invoke_const(access.cobj, std::addressof(result), arg_ptrs.data());
            return result;
        }
    }

    template <typename Type>
    [[nodiscard]] inline const uany_static_method* find_static_method_handle(
        std::string_view name) noexcept {
        const auto& info = uany_type_info_of<Type>();
        return find_static_method_in_type(info, name, nullptr);
    }

    template <typename Type>
    [[nodiscard]] inline const uany_static_method* find_static_method_handle(
        uany_name_key key) noexcept {
        const auto& info = uany_type_info_of<Type>();
        return find_static_method_in_type(info, key, nullptr);
    }

    template <typename Type, typename Ret, typename... Args>
    [[nodiscard]] inline const uany_static_method* find_static_method_handle(
        std::string_view name) noexcept {
        const auto& info = uany_type_info_of<Type>();
        return find_static_method_in_type(info, name, detail::method_signature_id<Ret, Args...>());
    }

    template <typename Type, typename Ret, typename... Args>
    [[nodiscard]] inline const uany_static_method* find_static_method_handle(
        uany_name_key key) noexcept {
        const auto& info = uany_type_info_of<Type>();
        return find_static_method_in_type(info, key, detail::method_signature_id<Ret, Args...>());
    }

    template <typename Ret, typename... Args>
    Ret invoke_static_method_handle(const uany_static_method* method, Args&&... args) {
        static_assert(!std::is_reference_v<Ret>,
                      "invoke_static_method_handle does not support reference return");
        if (!method) {
            uany_abort("invoke_static_method_handle: null method");
        }
        if (method->signature != detail::method_signature_id<Ret, Args...>()) {
            uany_abort("invoke_static_method_handle: signature mismatch");
        }
        std::array<void*, sizeof...(Args)> arg_ptrs = {
            const_cast<void*>(static_cast<const void*>(std::addressof(args)))...
        };
        if constexpr (std::is_void_v<Ret>) {
            method->invoke(nullptr, arg_ptrs.data());
            return;
        } else {
            Ret result{};
            method->invoke(std::addressof(result), arg_ptrs.data());
            return result;
        }
    }

    template <typename Ret, typename... Args>
    Ret invoke_static_method(const uany_type_info& info,
                             std::string_view name,
                             Args&&... args) {
        static_assert(!std::is_reference_v<Ret>,
                      "invoke_static_method does not support reference return");
        const auto* method = find_static_method_in_type(
            info,
            name,
            detail::method_signature_id<Ret, Args...>());
        if (!method) {
            uany_abort("invoke_static_method: method not found");
        }
        return invoke_static_method_handle<Ret>(method, std::forward<Args>(args)...);
    }

    template <typename Ret, typename... Args>
    Ret invoke_static_method(const uany_type_info& info,
                             uany_name_key key,
                             Args&&... args) {
        static_assert(!std::is_reference_v<Ret>,
                      "invoke_static_method does not support reference return");
        const auto* method = find_static_method_in_type(
            info,
            key,
            detail::method_signature_id<Ret, Args...>());
        if (!method) {
            uany_abort("invoke_static_method: method not found");
        }
        return invoke_static_method_handle<Ret>(method, std::forward<Args>(args)...);
    }

    template <typename Type, typename Ret, typename... Args>
    Ret invoke_static_method(std::string_view name, Args&&... args) {
        return invoke_static_method<Ret>(uany_type_info_of<Type>(),
                                         name,
                                         std::forward<Args>(args)...);
    }

    template <typename Type, typename Ret, typename... Args>
    Ret invoke_static_method(uany_name_key key, Args&&... args) {
        return invoke_static_method<Ret>(uany_type_info_of<Type>(),
                                         key,
                                         std::forward<Args>(args)...);
    }

    template <typename Type, typename... Args>
    [[nodiscard]] inline const uany_constructor* find_constructor_handle() noexcept {
        const auto& info = uany_type_info_of<Type>();
        if (!info.constructors) {
            return nullptr;
        }
        return find_constructor(*info.constructors,
                                detail::ctor_signature_id<Args...>());
    }

    template <typename Type, typename... Args>
    void invoke_constructor(uany& out, Args&&... args) {
        const auto& info = uany_type_info_of<Type>();
        if (!info.constructors) {
            uany_abort("invoke_constructor: missing constructors");
        }
        const auto* ctor = find_constructor(*info.constructors,
                                            detail::ctor_signature_id<Args...>());
        if (!ctor) {
            uany_abort("invoke_constructor: constructor not found");
        }
        std::array<void*, sizeof...(Args)> arg_ptrs = {
            const_cast<void*>(static_cast<const void*>(std::addressof(args)))...
        };
        ctor->construct_uany(static_cast<void*>(std::addressof(out)), arg_ptrs.data());
    }

    template <typename... Args>
    void invoke_constructor(const uany_type_info& info, uany& out, Args&&... args) {
        if (!info.constructors) {
            uany_abort("invoke_constructor: missing constructors");
        }
        const auto* ctor = find_constructor(*info.constructors,
                                            detail::ctor_signature_id<Args...>());
        if (!ctor) {
            uany_abort("invoke_constructor: constructor not found");
        }
        std::array<void*, sizeof...(Args)> arg_ptrs = {
            const_cast<void*>(static_cast<const void*>(std::addressof(args)))...
        };
        ctor->construct_uany(static_cast<void*>(std::addressof(out)), arg_ptrs.data());
    }

    template <typename Type, typename... Args>
    [[nodiscard]] uany construct(Args&&... args) {
        uany out;
        invoke_constructor<Type>(out, std::forward<Args>(args)...);
        return out;
    }

    template <typename... Args>
    [[nodiscard]] uany construct(const uany_type_info& info, Args&&... args) {
        uany out;
        invoke_constructor(info, out, std::forward<Args>(args)...);
        return out;
    }

    template <typename T>
    inline const uany_type_info& make_type_info_ref(std::string_view name) noexcept {
        const auto& methods = detail::method_info<T>();
        const auto& static_methods = detail::static_method_info<T>();
        const auto& ctors = detail::constructor_info<T>();
        const auto& bases = detail::base_info<T>();
        const auto attrs = detail::type_attributes<T>();
        static const uany_type_info info{
            name,
            sizeof(T),
            alignof(T),
            0,
            nullptr,
            nullptr,
            &methods,
            &static_methods,
            &ctors,
            &bases,
            attrs
        };
        return info;
    }

    template <typename T, typename... Fields>
    inline const uany_type_info& make_type_info_ref(std::string_view name,
                                                    Fields&&... fields) noexcept {
        static const uany_field field_array[] = { fields... };
        static const auto field_index = detail::make_field_index(field_array);
        const auto& methods = detail::method_info<T>();
        const auto& static_methods = detail::static_method_info<T>();
        const auto& ctors = detail::constructor_info<T>();
        const auto& bases = detail::base_info<T>();
        const auto attrs = detail::type_attributes<T>();
        static const uany_type_info info{
            name,
            sizeof(T),
            alignof(T),
            sizeof...(Fields),
            field_array,
            field_index.data(),
            &methods,
            &static_methods,
            &ctors,
            &bases,
            attrs
        };
        return info;
    }

    template <typename T>
    inline const uany_type_info& reflect(std::string_view name) noexcept {
        auto& slot = detail::type_info_ptr<T>();
        if (const auto* info = slot.load(std::memory_order_acquire)) {
            return *info;
        }
        const auto& info = make_type_info_ref<T>(name);
        slot.store(&info, std::memory_order_release);
        return info;
    }

    template <typename T, typename... Fields>
    inline const uany_type_info& reflect(std::string_view name, Fields&&... fields) noexcept {
        auto& slot = detail::type_info_ptr<T>();
        if (const auto* info = slot.load(std::memory_order_acquire)) {
            return *info;
        }
        const auto& info = make_type_info_ref<T>(name, std::forward<Fields>(fields)...);
        slot.store(&info, std::memory_order_release);
        return info;
    }

    template <typename T, typename... Fields>
    inline const uany_type_info& reflect(Fields&&... fields) noexcept {
        return reflect<T>(detail::type_name<T>(), std::forward<Fields>(fields)...);
    }

    template <typename T>
    inline const uany_type_info& register_type() noexcept {
        return reflect<T>();
    }

    template <typename T, auto... Members>
    inline const uany_type_info& register_type() noexcept {
        return reflect<T>(field<Members>()...);
    }

    template <typename T>
    inline const uany_type_info& register_type(std::string_view name) noexcept {
        return reflect<T>(name);
    }

    template <typename T, auto... Members>
    inline const uany_type_info& register_type(std::string_view name) noexcept {
        return reflect<T>(name, field<Members>()...);
    }

    template <typename T>
    class auto_reflect;

    template <typename T>
    inline void register_instance(T*) noexcept {
        using U = std::remove_cvref_t<T>;
        if (detail::type_info_ptr<U>().load(std::memory_order_acquire)) {
            return;
        }
        (void)auto_reflect<U>{};
    }

    template <typename T, typename... Fields>
    inline const uany_type_info& register_instance(T*, Fields&&... fields) noexcept {
        using U = std::remove_cvref_t<T>;
        return reflect<U>(std::forward<Fields>(fields)...);
    }

    template <auto... Members>
    struct uany_members {};

    template <typename T>
    class auto_reflect {
    private:
        template <typename>
        inline static constexpr bool dependent_false = false;

        template <typename>
        struct members_reflector;

        template <auto... Members>
        struct members_reflector<uany_members<Members...>> {
            template <typename U>
            static const uany_type_info& reflect_type() noexcept {
                return reflect<U>(field<Members>()...);
            }
        };

        static void ensure() noexcept {
            if (detail::type_info_ptr<T>().load(std::memory_order_acquire)) {
                return;
            }
            if constexpr (requires { { T::uany_reflect() } -> std::same_as<const uany_type_info&>; }) {
                (void)T::uany_reflect();
            } else if constexpr (requires { typename T::uany_members; }) {
                (void)members_reflector<typename T::uany_members>::template reflect_type<T>();
            } else {
                static_assert(dependent_false<T>,
                              "auto_reflect requires T::uany_reflect() or T::uany_members");
            }
        }

    public:
        auto_reflect() noexcept { ensure(); }
    };

    template <typename T>
    [[nodiscard]] constexpr bool is_equality_comparable() noexcept {
        using U = std::remove_cvref_t<T>;
        return std::equality_comparable<U>;
    }

    template <typename T, std::size_t InlineSize, typename Allocator>
    T* uany_cast(basic_uany<InlineSize, Allocator>* value) noexcept {
        static_assert(std::is_object_v<T>, "uany_cast<T>(basic_uany*) requires object type");
        using U = std::remove_cv_t<T>;
        if (!value) {
            return nullptr;
        }
        using self_type = basic_uany<InlineSize, Allocator>;
        const auto* vtable = value->vtable_;
        if (vtable == &self_type::template small_vtable<U>() ||
            vtable == &self_type::template heap_vtable<U>()) {
            return self_type::template as_ptr<U>(value->data_);
        }
        return nullptr;
    }

    template <typename T, std::size_t InlineSize, typename Allocator>
    const T* uany_cast(const basic_uany<InlineSize, Allocator>* value) noexcept {
        static_assert(std::is_object_v<T>, "uany_cast<T>(const basic_uany*) requires object type");
        using U = std::remove_cv_t<T>;
        if (!value) {
            return nullptr;
        }
        using self_type = basic_uany<InlineSize, Allocator>;
        const auto* vtable = value->vtable_;
        if (vtable == &self_type::template small_vtable<U>() ||
            vtable == &self_type::template heap_vtable<U>()) {
            return self_type::template as_ptr<U>(value->data_);
        }
        return nullptr;
    }

    template <typename T, std::size_t InlineSize, typename Allocator>
    T& uany_cast(basic_uany<InlineSize, Allocator>& value) {
        using U = std::remove_reference_t<T>;
        using V = std::remove_cv_t<U>;
        auto* ptr = uany_cast<V>(&value);
        if (!ptr) {
            uany_abort("uany_cast: bad cast");
        }
        if constexpr (std::is_reference_v<T>) {
            return static_cast<T>(*ptr);
        } else {
            return *ptr;
        }
    }

    template <typename T, std::size_t InlineSize, typename Allocator>
    const T& uany_cast(const basic_uany<InlineSize, Allocator>& value) {
        using U = std::remove_reference_t<T>;
        using V = std::remove_cv_t<U>;
        auto* ptr = uany_cast<V>(&value);
        if (!ptr) {
            uany_abort("uany_cast: bad cast");
        }
        if constexpr (std::is_reference_v<T>) {
            return static_cast<T>(*ptr);
        } else {
            return *ptr;
        }
    }

    template <typename T, std::size_t InlineSize, typename Allocator>
    T uany_cast(basic_uany<InlineSize, Allocator>&& value) {
        using U = std::remove_reference_t<T>;
        using V = std::remove_cv_t<U>;
        auto* ptr = uany_cast<V>(&value);
        if (!ptr) {
            uany_abort("uany_cast: bad cast");
        }
        if constexpr (std::is_reference_v<T>) {
            return static_cast<T>(*ptr);
        } else {
            return static_cast<T>(std::move(*ptr));
        }
    }
}
