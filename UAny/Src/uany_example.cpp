import unicon_any;
import std;

#include "unicon_any_reflect.h"

// 리플렉션 대상 타입 예시.
struct Entity {
    int id = 0;
    std::string name;

    Entity() = default;
    Entity(int id_value, std::string name_value) {
        id = id_value;
        name = std::move(name_value);
    }

    void rename(std::string_view new_name) {
        name = std::string(new_name);
    }

    int id_times(int mul) const {
        return id * mul;
    }

    static int next_id(int base) {
        return base + 1;
    }
};

// 상속된 타입도 베이스 메타데이터로 탐색 가능합니다.
struct Player : Entity {
    float hp = 0.0f;

    Player() = default;
    Player(int id_value, std::string name_value, float hp_value) {
        id = id_value;
        name = std::move(name_value);
        hp = hp_value;
    }

    void heal(float amount) {
        hp += amount;
    }

    static Player spawn(int id_value, std::string name_value, float hp_value) {
        return Player{id_value, std::move(name_value), hp_value};
    }
};

// 속성(메타데이터) 예시.
UANY_ATTR_VIEW(hp_attrs,
               UANY_ATTR("range", "0-100"),
               UANY_ATTR("unit", "hp"));
UANY_ATTR_VIEW(rename_attrs,
               UANY_ATTR("doc", "Rename an entity"));

// 이름 해시 캐시(핫패스 lookup 최적화).
UANY_NAME_KEY_VAR(kRename, "rename");
UANY_NAME_KEY_VAR(kIdTimes, "id_times");
UANY_NAME_KEY_VAR(kHeal, "heal");
UANY_NAME_KEY_VAR(kName, "name");
UANY_NAME_KEY_VAR(kHp, "hp");
UANY_NAME_KEY_VAR(kNextId, "next_id");
UANY_NAME_KEY_VAR(kSpawn, "spawn");

// 타입 단위 속성 등록.
UANY_TYPE_ATTRIBUTES(Entity, UANY_ATTR("category", "core"));
UANY_TYPE_ATTRIBUTES(Player, UANY_ATTR("category", "actor"));

// 메서드 등록.
UANY_METHODS(Entity,
             UANY_METHOD_NAMED_ATTR(Entity, rename, "rename", rename_attrs),
             UANY_METHOD(Entity, id_times));

// 정적 메서드 등록.
UANY_STATIC_METHODS(Entity,
                    UANY_STATIC_METHOD(Entity, next_id));

// 생성자 등록.
UANY_CTORS(Entity,
           UANY_CTOR(Entity),
           UANY_CTOR_ARGS(Entity, int, std::string));

// 필드 등록.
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

// 상속 관계 등록.
UANY_BASES(Player,
           UANY_BASE(Player, Entity));

UANY_REFLECT(Player,
             UANY_FIELD_ATTR(Player, hp, hp_attrs));

int main() {
    std::cout << "[uany 기본 사용법]\n";
    // 값 보관/변환.
    unicon::uany value = 42;
    std::cout << "int=" << unicon::uany_cast<int>(value) << "\n";

    // 다른 타입으로 교체.
    value.emplace<std::string>("hello");
    std::cout << "string=" << unicon::uany_cast<std::string>(value) << "\n";

    // 비교 연산(동일 타입일 때만 의미 있음).
    unicon::uany other = std::string("hello");
    std::cout << "equals=" << (value == other) << "\n";

    std::cout << "\n[리플렉션 사용법]\n";
    // uany에 타입을 담고 리플렉션으로 접근합니다.
    Player player{42, "Nahgie", 87.5f};
    unicon::uany player_any = player;

    // 필드 조회/수정.
    std::cout << "name=" << unicon::set_field_ref<Player, std::string>(player_any, kName) << "\n";
    unicon::set_field_ref<Player, float>(player_any, kHp) = 100.0f;

    // 이름 키로 메서드 호출(베이스 메서드도 탐색됨).
    UANY_INVOKE(Player, void, player_any, kRename, std::string_view{"Hero"});
    int id_times = UANY_INVOKE(Player, int, player_any, kIdTimes, 2);

    // 핸들을 캐싱해 호출 비용을 줄입니다.
    const auto* heal_handle = UANY_METHOD_HANDLE_KEY(Player, kHeal);
    UANY_INVOKE_HANDLE(Player, void, player_any, heal_handle, 5.0f);

    // 정적 메서드 호출.
    const auto* next_id_handle = UANY_STATIC_METHOD_HANDLE_KEY(Entity, kNextId);
    int next = UANY_INVOKE_STATIC_HANDLE(int, next_id_handle, 99);

    // 생성자 메타데이터로 uany 생성.
    unicon::uany created = UANY_CONSTRUCT(Player, 7, std::string("Zara"), 10.0f);

    // 타입/필드 속성 조회.
    const auto& info = unicon::uany_type_info_of<Player>();
    const auto* hp_field = unicon::find_field(info, kHp);

    std::cout << "after_rename=" << unicon::set_field_ref<Player, std::string>(player_any, kName) << "\n";
    std::cout << "id_times=" << id_times << "\n";
    std::cout << "next_id=" << next << "\n";
    std::cout << "created_name=" << unicon::set_field_ref<Player, std::string>(created, kName) << "\n";
    if (hp_field && hp_field->attributes.count > 0) {
        std::cout << "hp_attr=" << hp_field->attributes.attributes[0].name << "\n";
    }
    std::cout << "type_attrs=" << info.attributes.count << "\n";
}
