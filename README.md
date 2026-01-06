# UAny

RTTI 없이 동작하는 `unicon::uany`와 경량 리플렉션을 제공합니다.  
예외 대신 `abort`로 실패를 알리며, C++20 모듈 기반으로 구성되어 있습니다.

## 빌드

- C++20 모듈 지원 컴파일러 필요
- Visual Studio 프로젝트(`UAny.slnx`) 사용

## uany 기본 사용법

```cpp
import unicon_any;
import std;

int main() {
    unicon::uany value = 42;
    int v = unicon::uany_cast<int>(value);

    value.emplace<std::string>("hello");
    std::string s = unicon::uany_cast<std::string>(value);

    bool has = value.has_value();
    return has ? 0 : 1;
}
```

## 리플렉션 등록 (매크로)

`UAny/Src/unicon_any_reflect.h`를 포함하고 매크로로 등록합니다.

```cpp
import unicon_any;
import std;

#include "unicon_any_reflect.h"

struct Entity {
    int id = 0;
    std::string name;
    void rename(std::string_view n) { name = std::string(n); }
    int id_times(int mul) const { return id * mul; }
    static int next_id(int base) { return base + 1; }
};

struct Player : Entity {
    float hp = 0.0f;
    void heal(float amount) { hp += amount; }
    static Player spawn(int id, std::string name, float hp) {
        return Player{id, std::move(name), hp};
    }
};

UANY_ATTR_VIEW(hp_attrs, UANY_ATTR("range", "0-100"));
UANY_TYPE_ATTRIBUTES(Entity, UANY_ATTR("category", "core"));
UANY_TYPE_ATTRIBUTES(Player, UANY_ATTR("category", "actor"));

UANY_METHODS(Entity,
             UANY_METHOD(Entity, rename),
             UANY_METHOD(Entity, id_times));
UANY_STATIC_METHODS(Entity,
                    UANY_STATIC_METHOD(Entity, next_id));
UANY_CTORS(Entity,
           UANY_CTOR(Entity),
           UANY_CTOR_ARGS(Entity, int, std::string));
UANY_REFLECT(Entity,
             UANY_FIELD(Entity, id),
             UANY_FIELD(Entity, name));

UANY_METHODS(Player,
             UANY_METHOD(Player, heal));
UANY_STATIC_METHODS(Player,
                    UANY_STATIC_METHOD(Player, spawn));
UANY_CTORS(Player,
           UANY_CTOR(Player),
           UANY_CTOR_ARGS(Player, int, std::string, float));
UANY_BASES(Player,
           UANY_BASE(Player, Entity));
UANY_REFLECT(Player,
             UANY_FIELD_ATTR(Player, hp, hp_attrs));
```

## 리플렉션 사용

```cpp
UANY_NAME_KEY_VAR(kRename, "rename");
UANY_NAME_KEY_VAR(kHeal, "heal");
UANY_NAME_KEY_VAR(kHp, "hp");
UANY_NAME_KEY_VAR(kNextId, "next_id");

Player player{42, "Nahgie", 87.5f};
unicon::uany any = player;

// 필드 접근/수정.
unicon::set_field_ref<Player, float>(any, kHp) = 100.0f;

// 메서드 호출.
UANY_INVOKE(Player, void, any, kRename, std::string_view{"Hero"});
UANY_INVOKE(Player, void, any, kHeal, 12.5f);

// 핫패스: 핸들 캐싱.
const auto* heal_handle = UANY_METHOD_HANDLE_KEY(Player, kHeal);
UANY_INVOKE_HANDLE(Player, void, any, heal_handle, 5.0f);

// 정적 메서드 호출.
const auto* next_id_handle = UANY_STATIC_METHOD_HANDLE_KEY(Entity, kNextId);
int next = UANY_INVOKE_STATIC_HANDLE(int, next_id_handle, 99);

// 생성자 메타데이터로 uany 생성.
unicon::uany created = UANY_CONSTRUCT(Player, 7, std::string("Linette"), 10.0f);

// 속성 조회.
const auto& info = unicon::uany_type_info_of<Player>();
const auto* hp_field = unicon::find_field(info, kHp);
if (hp_field && hp_field->attributes.count > 0) {
    std::string_view attr_name = hp_field->attributes.attributes[0].name;
}
```

## 핫패스 최적화 팁

- `UANY_NAME_KEY_VAR`로 이름 해시를 미리 캐시
- `UANY_METHOD_HANDLE_*` / `UANY_STATIC_METHOD_HANDLE_*`로 핸들 캐싱
- 반복 호출 루프에서는 핸들/키 기반 호출을 권장

## 예제

- `UAny/Src/uany_example.cpp`
