# 잔여 손잡이와 지면, 손바닥 간격

Duel.h 기어 연동과 EdgeRig의 잔여 형상 적용분에 이어 사용한다. 공용 Armory.inl의 BladeMount 상단에서만 변경된다. present, carry, solve와 clearTip 모두 손잡이 공간에서 동일한 WeaponRemnant::trim을 쓴다. 철퇴 머리가 떨어진 뒤에는 두꺼운 철퇴 머리용 회피 반경을 쓰지 않는다. 말의 주둥이와 무기 사이를 벌리는 계산에는 손에 남은 길이만 들어간다.

Tests/noon_a_gear_grip.cpp와 기존 weapon_grip, lead_ride_blade를 C++17 -O2 -UNDEBUG -Wall -Wextra -Werror로 실행한다. 12개 조합에서 바닥과 손바닥 간격, 기마와 보행 1,152자세를 확인한다. UE에서 손잡이가 붙은 위치와 지면, 말 머리에 대한 실제 근접 검수는 통합본에서 한다.
