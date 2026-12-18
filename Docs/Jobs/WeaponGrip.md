# I1 · 손바닥과 무기 손잡이의 고정

CastMotion.cpp의 모션 표본을 얻은 뒤 기존 Reach와 같은 모델 공간에서 `WeaponGrip::solve(left, right, handle, weight, limits)`를 호출한다. 어깨·팔꿈치·손목 위치와 손목에서 손바닥 접점까지의 오프셋, 손 폭은 m다. UE cm를 100으로 나눈다. 장비와 손 모양에 맞춰 오프셋을 미리 회전한다. 사용할 수 없는 팔은 available을 거짓으로 둔다.

butt에서 front로 향하는 손잡이 축에서 fore와 rear는 끝단으로부터의 거리(m)다. leftForward로 앞손을 고른다. 손 폭과 12 mm 여유를 확보하고 짧으면 뒷손을 놓는다. 앞팔이 없으면 자동으로 무기를 바꾸지 않는다. weight를 1에서 0으로 내리면 원래 모션으로 복귀한다. 손을 바꿀 때는 이전 고정을 풀고 새 손에 가중치를 올린다.

assigned가 참인 쪽에만 pose를 사용해 쇄골·위팔·아래팔 순으로 회전을 맞춘다. clavicle은 쇄골 이동 한계(m), shoulderTurn은 원래 위팔 방향에서 허용하는 회전, minFlex와 maxFlex는 팔을 편 상태 기준 팔꿈치 굽힘 한계(rad)다. target은 손바닥 목표이고 error는 잔여 거리(m)다. 닿지 않으면 오차를 남긴다. 손목 회전과 손가락은 기존 모션을 보존한다. Armory.inl의 손 부착 결과를 같은 프레임의 목표로 되먹이지 않는다.

짧은 검·긴 창·양손 겹침, 좌우 대칭, 팔 비활성화, 360방향 관절 한계와 해제 보간을 검사했다. 한계값은 리그별로 조정해야 하며 무기 소켓 오프셋과 손가락 관통은 통합 시 확인한다.

저장소 루트에 `Saved`를 만든 뒤 `c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/weapon_grip.cpp -o Saved/weapon_grip`로 빌드하고 실행한다. 독립 C++17과 UBSan 검사를 통과했다. 공통 호출부와 에셋은 변경하지 않았다. UE 5.9 빌드와 PIE는 미검증이다.
