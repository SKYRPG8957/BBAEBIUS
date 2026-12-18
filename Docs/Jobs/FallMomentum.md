# F2 · 넘어지는 동안의 무기 접촉

낙상 모션과 Chaos 포즈가 확정된 뒤 직전·현재의 손잡이와 칼끝을 Blade로 쌍지어 `FallMomentum::first(from, to, thickness, dt, owner, bodies, count)`에 넣는다. Impact.inl의 신체 캡슐은 월드 변환 후 양쪽 반구 중심을 Axis로 기록한다. UE cm는 0.01을 곱해 m로 바꾼다. thickness는 검 반경(m), dt는 초다. 순간 이동과 재시작은 두 표본을 새로 만든다. 시간 간격이 0.25초를 넘으면 입력을 거른다.

Capsule마다 actor와 고유 part, 해당 낙상에서의 alreadyTouched를 넘긴다. 이전 접촉은 repeated, 처음 닿은 자기 몸은 self, 나머지는 other에 첫 사건을 보관한다. found일 때만 seconds(프레임 시작 이후 초), point(월드 m), relative(무기에서 신체 속도를 뺀 m/s), speed(그 크기)를 읽는다. 동시 접촉은 actor, part 오름차순이다. 누적 접촉 표는 호출자가 낙상 시퀀스별로 관리한다. 분리된 부위는 입력에서 제외한다. 게임 충돌 정보만 제공하며 피해와 승패를 변경하지 않는다.

손잡이와 캡슐 축 끝은 선형, 검은 짧은 회전 호로 보간한다. 정확히 반 바퀴이면 기준축으로 회전면을 정하므로 큰 회전은 중간 포즈를 권한다. 상대 이동 상한과 분리 평면 쪽의 속도·가속 상한으로 시간을 전진시키며 허용 간격은 0.02 mm, 캡슐당 최대 256회다. 반복 한계를 넘긴 미확정 접촉은 반환하지 않는다. 정지한 무기, 고속 통과, 역방향 이동, 평행·점 캡슐, 1 m 활주 중 0.1 mm 간격이 닫히는 경우, 0.5 mm 차이의 근접 통과, 동시 접촉 순서와 30/60/120 Hz 회전의 해석적 첫 접점을 검사했다.

저장소 루트에 `Saved`를 만든 뒤 `c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/fall_momentum.cpp -o Saved/fall_momentum`로 빌드하고 실행한다. 독립 C++17과 UBSan 검사를 통과했다. 공통 호출부와 에셋은 변경하지 않았다. UE 5.9 빌드와 PIE는 미검증이다.
