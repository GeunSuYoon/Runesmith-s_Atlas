# T042 무료 Fab 에셋 후보 조사
- 마일스톤: M3 이후 외형 보강 (마감 2026-12-13)
- 담당: Gemini
- 브랜치: 지금 체크아웃된 `feat-asset` 그대로 (브랜치를 바꾸지 않는다)
- 먼저 읽을 것: `AGENTS.md`, `README.md` 5장(룬)·7장(던전·적), `Docs/Rules/GenerateRules.md` 4.3(외부 에셋)

## 배경
게임은 지금 엔진 큐브와 마네킹으로만 되어 있어 외형을 맞추는 중이다. 사용자가 이미 받아 둔 에셋(`feat-asset` 브랜치에 아직 추적되지 않음):
- `RA/Content/InfinityBlade/` — Infinity Blade Warriors·Weapons + 애니메이션
- `RA/Content/Enemy/` — Paragon 계열 Gruntling 적·무기·이펙트
- `RA/Content/Spider/` — 거미

이것과 겹치지 않는, **지금 무료인** Fab 에셋 후보를 찾는다. Claude가 먼저 찾아 본 단서(직접 확인 필요):
- Quixel Megascans 전체가 2026-11 Fab에서 다시 무료가 되었다는 보도 — 광산·동굴 스캔 에셋 후보
- Epic의 무료 Niagara Examples Pack(UE 5.7, 50개 이상 시스템: 타격·불·번개·폭발·먼지)
- Modern Monkey Studios의 무료 검 효과음 30종

## 할 일
아래 분야별로 후보를 찾는다(우선순위 순). **조사만 한다.** 다운로드·Fab에서 무료 받기·계정 작업은 하지 않는다(사용자가 한다).
1. 광산·동굴 환경: 바닥·벽·통로 모듈, 나무 버팀목, 레일·광차, 광석, 횃불·조명 소품
2. 적 크리처(애니메이션 포함): 광산 벌레(웅크린 뒤 돌진), 광석 딱정벌레(단단한 등껍질), 광산 박쥐
3. VFX: 타격 불꽃, 화염, 번개, 폭발, 먼지, 방어막
4. SFX: 무기 휘두름·타격, 피격, 동굴 환경음, UI 클릭
5. 무기: 망치·창 — 먼저 `RA/Content/InfinityBlade/InfinityBladeWeapons/Weapons` 폴더 이름을 읽어 이미 있는지 적는다
6. UI: 아이템·룬 아이콘, 한글이 나오는 글꼴

후보마다 적는다: 이름 · Fab 링크 · **현재 가격(페이지를 직접 열어 무료인 것만 "무료", 기한부면 마감일)** · 라이선스 · 지원 엔진 버전(프로젝트 UE 5.8) · 대략 용량 · 이 게임의 어디에 쓰는지. 확인이 불확실하거나 용량이 큰 것(500MB 이상)은 표시한다.

## 수정 가능한 파일
- `Docs/Tasks/T042-free-fab-asset-search.md` (이 파일의 "완료 보고" 칸만)

다른 파일은 고치지 않는다. 같은 폴더에서 Claude가 에셋 적용 작업을 하고 있으니 git 브랜치를 바꾸거나 커밋하지 않는다.

## 완료 기준
- [ ] 6개 분야마다 후보가 1개 이상 있거나, 없으면 "찾지 못함"과 찾아 본 곳
- [ ] 모든 후보에 링크와 직접 확인한 가격

## 에디터에서 해야 할 일
- 없음

## 완료 보고 (수행자가 작성)
- 조사일: 2026-12-11. Fab(https://www.fab.com) 상세 페이지 35개를 비로그인 상태로 직접 열어 가격을 확인했다. 받기·다운로드·계정 작업은 하지 않았다. 가격은 한국 지역 표시(₩) 기준이다.
- 공통 주의:
    - Fab 상세 페이지에는 용량이 나오지 않는다. 그래서 아래 표의 용량은 대부분 "미표시"이고, 500MB 이상일 수 있는 것만 ⚠로 표시했다.
    - `Personal 무료 / Professional 유료` 표시는 Personal 라이선스만 무료라는 뜻이다. Fab 규정상 연 매출 10만 달러 미만 개인·소규모 팀이 Personal 대상이다. 1인 학습·포트폴리오 프로젝트라면 해당하지만, 상업 출시 규모라면 다시 확인해야 한다.
    - CC-BY 에셋은 크레딧 표기가 필요하다.
- 후보 표:

**1. 광산·동굴 환경**

| 이름 (판매자) | 링크 | 가격 | 라이선스 | UE 버전 | 용량 | 쓰는 곳 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| Old Mine (Quixel Megascans) | https://www.fab.com/listings/dc4dc139-f3a3-4375-875f-d1831506953e | 무료 | Standard | 5.4–5.9 | 미표시 ⚠ 스캔 61종이라 클 수 있음 | **1순위.** 통로·버팀목·레일·광차·석탄 61종. 01_OldMine 바닥·벽·통로 전부 |
| Soul: Cave (Epic Games) | https://www.fab.com/listings/75f42402-40bb-4a1b-b557-18e2c9604273 | 무료 | Standard | 미확인 (UE 포맷만 표시) | 미표시 ⚠ 구 데모 프로젝트라 클 가능성 | 동굴 암벽·조명 분위기 참고, 바위 메시 |
| KHS - Billemotdonggul Lava Tube Pack (국가유산청) | https://www.fab.com/listings/dd5161df-b9b5-424c-85c3-af7527ce301c | 무료 | CC-BY | 5.6–5.7 | 미표시 ⚠ 스캔 | 용암 동굴 스캔. 깊은 층 동굴 방 |
| Modular Subway Tunnels (Abandoned World) | https://www.fab.com/listings/99cf1f16-23a4-4a61-9e66-bd86ccfa44c2 | **기한부 무료**, 2026-12-15 23:59까지 (정가 ₩26,276) | Personal (Standard) | 4.19–4.27, 5.0–5.8 | 미표시 | 레일·터널 모듈. 현대 산업 스타일이라 톤이 맞는지 확인 필요 |
| Stylized Crystal Pack (sensh1) | https://www.fab.com/listings/ac4247b8-e7b8-4826-92b2-1cf5ebfedeac | 무료 | CC-BY | 5.6–5.7 | 미표시 | 결정 덩어리 9 + 단일 결정 7 + 바위 8, 발광 머티리얼. 광석·룬 광맥 |
| DEMO: Low Poly Mining Pack (Emilulz) | https://www.fab.com/listings/560185ae-19ea-41d7-9851-f0dfa64d24e5 | 무료 | Standard | 미확인 | 미표시 | 곡괭이·삽·헬멧·다이너마이트·석탄·광석 소품 8종. 로우폴리라 스캔 에셋과 섞으면 톤이 다를 수 있음 |
| Icelandic Porous Rock (Quixel Megascans) | https://www.fab.com/listings/5fc66c1c-7dfd-4e4c-ae11-882c25c1d9e4 | 무료 | Standard | 미표시 | 미표시 | 바위 단품. Megascans가 다시 무료가 된 것을 확인한 표본 |
| Free Torch Fire (CodePhase Games) | https://www.fab.com/listings/7437ae0c-d67c-4f0a-af81-d03774cfdb82 | 무료 | Standard | 5.1–5.8 | 미표시 | 벽 횃불·불 조명 소품 |

- Megascans 확인: "megascans rock" 검색 결과가 "From Free"로 나왔고, 상세 페이지 두 개(Old Mine, Icelandic Porous Rock)에서도 무료로 표시됐다. Claude가 찾은 "2026-11 재무료화" 보도와 맞다.

**2. 적 크리처 (애니메이션 포함)**

벌레·애벌레·딱정벌레·박쥐 중 무료이고 애니메이션이 있는 것은 **찾지 못했다**. 대신 쓸 수 있는 후보:

| 이름 (판매자) | 링크 | 가격 | 라이선스 | UE 버전 | 용량 | 쓰는 곳 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| Stylized Ant (Anna Vorobeva) | https://www.fab.com/listings/da2e1374-ca5d-4f13-9245-72cebfb3bac6 | 무료 | Standard | 5.1–5.8 | 미표시 | 애니메이션 21종(공격 2·사망 2·회피 2·대기 2·점프·달리기·걷기·옆걸음 2·기절·피격 4·발견) + AnimBP. **광석 딱정벌레**로 대체(색·스케일 조정). 회피·기절 모션이 있어 등껍질 경직 연출에 쓸 수 있음 |
| Monster for Survival Game PBR Polyart (Dungeon Mason) | https://www.fab.com/listings/9fdd1645-600d-460f-be4b-0b6421b7cf38 | 무료 | Standard | 4.19–4.27, 5.0–5.8 | 미표시 | 로우폴리 몬스터 8종(날벌레형·슬라임 포함), 종마다 애니메이션 약 16개. 날벌레형은 **광산 박쥐**, 슬라임·유충형은 **광산 벌레**로 대체 가능. 아트 톤(폴리아트) 확인 필요 |
| Cinematic Dragonfly (ROTU) | https://www.fab.com/listings/51182fab-2d08-42be-aaad-f90a782775b4 | 무료 | CC-BY | 5.4 | 미표시 | Control Rig와 상태 머신(비행·호버·착지). 구운 애니메이션 클립이 있는지 미확인이라 우선순위 낮음 |

- 찾아 본 곳: Fab 검색에 UE·무료 필터를 걸고 "worm", "larva", "bat", "beetle", "insect"로 검색. 관련 없는 결과나 2D 스프라이트만 나왔다.

**3. VFX**

| 이름 (판매자) | 링크 | 가격 | 라이선스 | UE 버전 | 용량 | 쓰는 곳 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| Niagara Examples Pack (Epic Games) | https://www.fab.com/listings/0e188eca-4e54-4fb2-a9ed-d8b8a565e600 | 무료 | Standard | 5.7 (5.8에서 열면 업그레이드됨) | 미표시 ⚠ 갤러리 레벨 포함이라 클 수 있음 | **1순위.** 폭발·임팩트·스파크·불·연기·번개·버프/디버프·발자국. 타격 불꽃, 불꽃 룬, 번개 룬, 폭발 |
| Realistic Fire & Explosion VFX Vol.1 - FREE Starter Pack (DeepBlues) | https://www.fab.com/listings/2adf4e4e-5f1d-4543-9e8c-192fe3c9a8ed | 무료 | Standard | 5.6–5.7 | 미표시 | Niagara 10종(불 7, 폭발 3). 화염 지속 피해, 폭발 룬 |
| Realistic Starter VFX Pack Vol 2 (FX Cat UA) | https://www.fab.com/listings/ac2818b3-7d35-4cf5-a1af-cbf8ff5c61c1 | "From free" (Personal 무료로 보이나 등급 표시는 미확인) / 유료 등급 ₩43,800 | Standard | 4.18–4.27, 5.0–5.8 | 미표시 | 56종(스파크·타격·폭발·불·증기·연기·파괴·피). 타격·먼지 |
| Simple Lightning FX (Grimza) | https://www.fab.com/listings/90f37b0c-f672-4750-869a-5fa4452d5676 | Personal 무료 / Professional ₩21,890 | Standard | 5.3–5.8 | 미표시 | 번개 룬 |
| Basic Shield VFX (Dream World) | https://www.fab.com/listings/6e8c049b-b728-423b-97a6-2d4c52348942 | Personal 무료 / Professional ₩4,360 | Standard | 5.5–5.7 | 미표시 | 방어막 룬, 적 방어막 |

- 먼지: Niagara Examples Pack의 연기·발자국 먼지와 FX Cat 팩의 연기·파괴 효과로 쓸 수 있다. 먼지 전용 팩은 따로 찾지 않았다.

**4. SFX**

| 이름 (판매자) | 링크 | 가격 | 라이선스 | UE 버전 | 용량 | 쓰는 곳 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| Free Realistic Sword Sound Effects Pack (Modern Monkey Studios) | https://www.fab.com/listings/041c5773-f40e-4ae6-bb8b-8a3f36b20c27 | 무료 | Standard | 4.27, 5.0–5.6 (WAV라 5.8에서도 임포트 가능할 것으로 봄) | 미표시 | 공격 13·짧은 공격 2·휘두름 6·발도 4·연마 3. 무기 휘두름, 대장간 연마 연출 |
| METALLIC – 50 Impact Sound Effects (Dark Fantasy Studio) | https://www.fab.com/listings/dd15984f-4267-4bd5-81f0-ca106c3044ed | 무료 | Standard | 5.0–5.8 | 미표시 | Sound Wave 50 + Sound Cue 50. 망치 타격, 등껍질 피격, 광석 채굴 |
| Caves and Dungeons (Sonus Novum) | https://www.fab.com/listings/9ef17452-1566-4cb8-a8a3-d41d2c9549ed | 무료 | Standard | 5.4–5.6 | 미표시 | 반복 재생용 동굴·던전 환경음 14곡. 01_OldMine 배경음 |
| Softline UI Sounds FREE (The Cooked Works) | https://www.fab.com/listings/794dee6b-bf7c-49f2-a068-58a6582bec0c | 무료 | Standard | UE 패키지 없음 (추가 파일에 WAV·OGG 원본) | Unity 패키지 2.72MB | UI 클릭 50종. WAV를 직접 임포트 |

- 피격음: 위 METALLIC 팩과 Sword 팩의 타격음을 같이 쓴다. 생물 피격음(비명 등)은 찾지 못했다. "sword swing" 검색 결과는 메시와 애니메이션뿐이었다.

**5. 무기 (망치·창)**

| 이름 (판매자) | 링크 | 가격 | 라이선스 | UE 버전 | 용량 | 쓰는 곳 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| Free Melee Weapon Pack (PBR and Stylized) (Tesseract Assets) | https://www.fab.com/listings/da6e582c-c12b-4768-b67f-8e248339c071 | Personal 무료 / Professional ₩7,280 | Standard | 5.0–5.8 | 미표시 | **창 1순위.** UE5 마네킹 스케일, 손잡이 피벗 설정, 500–2k 트라이앵글 |
| Free Fantasy Weapon Sample Pack (AFox1) | https://www.fab.com/listings/d5be0dc9-1a41-4be2-a63a-5ed436f3445d | Personal 무료 / Professional ₩7,280 | Standard | 4.15–4.27, 5.0–5.8 | 미표시 | 무기 12종(Static·Skeletal Mesh), 창 태그. 4K 텍스처 |
| GanzSe FREE Weapons - Fantasy Low Poly Pack (GanzSe) | https://www.fab.com/listings/8d570eec-44d7-40eb-b02d-c77600146600 | 무료 | CC-BY | 5.4–5.8 | 미표시 | 로우폴리 15종 × 3색, 창 포함. 아트 톤이 다르므로 예비 후보 |

**6. UI**

| 이름 (판매자) | 링크 | 가격 | 라이선스 | UE 버전 | 용량 | 쓰는 곳 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| Dark Fantasy Runes, Scrolls & Books - 2D Icons (Vol. 02) (M-Xing Studio) | https://www.fab.com/listings/6a6f913f-8c9f-43cc-9023-62246eef15f2 | 무료 | Standard | 5.1–5.8 | 미표시 | 512px 아이콘 20개(룬석 9). **룬 아이콘** 임시용. AI 생성 표시 있음 |
| Beast Trophies - 40 Creature Bone & Hunting Loot Icons (The Higalina Vault) | https://www.fab.com/listings/11ae3219-52f6-4edf-8f3c-694ee50ed8c2 | 무료 | Standard | 미확인 (설명상 .uasset 포함) | 미표시 | 부산물(뼈·껍질) 아이템 아이콘 40개. AI 생성 표시 있음 |
| FREE 24 Curated RPG Prop & Inventory Icons (IAMPOPO Studio) | https://www.fab.com/listings/70ebd354-5bea-4e65-a97f-2e9d254ee1c2 | 무료 | Standard | UE 패키지 없음 (PNG ZIP) | Unity 패키지 6.29MB | 소비 아이템·소품 아이콘 24개 |
| Magic Spells - 40 Fantasy Icons (The Higalina Vault) | https://www.fab.com/listings/27e0ed70-18c9-434b-9a00-4ed850ba71a8 | 무료 | Standard | 미확인 | Unity 패키지 54.69MB | 룬 효과·스킬 아이콘 |
| Shields - 40 Fantasy Icons (The Higalina Vault) | https://www.fab.com/listings/864a3406-ae3a-446c-b886-3b1d65a3cf36 | 무료 | Standard | UE 탭에 버전 없음 (추가 파일만) | Unity 패키지 27.68MB | 방어구 아이콘 |

- **한글 글꼴: Fab에서 찾지 못함.** 찾아 본 곳은 다음과 같다.
    - "korean font", "hangul", UI 유형 "korean" 검색: 0건이거나 한국 전통 건축 소품만 나왔다.
    - 무료 UE UI Fonts 카테고리: JpFontPack(일본어 전용, https://www.fab.com/listings/872c7fe3-1880-4eb6-bd06-3666248dbad5)과 Cooked Sans(라틴 문자 전용)만 있었다.
    - Fab 밖의 Google Fonts에 있는 SIL OFL 한글 글꼴(Noto Sans KR, 나눔고딕 등)이 대안이지만, 이번 범위(Fab)가 아니어서 페이지와 라이선스는 확인하지 않았다.
- 이미 받은 에셋으로 해결되는 것:
    - **망치: 해결됨.** `RA/Content/InfinityBlade/InfinityBladeWeapons/Weapons/Blunt/`에 망치·둔기 23종이 있다(`Blunt_CrudeHammer`, `Blunt_StoneHammer`, `Blunt_RockyHammer`, `Blunt_Hellhammer`, `Blunt_JudgeHammer`, `Blunt_Pulverizer` 등). `Weapon_ForgingHammers/`에는 대장간 망치 SK 메시(`SK_Forging_ForgeHammer01/02`, `SK_Forging_Mallet_02/03`)가 있어 대장간 연출에도 쓸 수 있다.
    - **창: 없음.** `Staff/`에는 `SM_Stf_StaffofAncients` 한 개뿐이고 창 폴더는 없다. 지팡이를 창 대용으로 쓰거나 위 5번 후보로 보충해야 한다.
    - 곡괭이형 무기: `Blade/Axes/Blade_BohntaPick`이 있다(광산 분위기 무기나 NPC 소품).
    - 거미: `RA/Content/Spider/`에 거미 SK와 애니메이션 7종(공격 2·피격·사망·대기 2·걷기)이 있다. 동굴 적 한 종은 바로 쓸 수 있다.
    - 인간형 적: `RA/Content/Enemy/`의 Gruntling(애니메이션·무기 포함).
    - 이펙트: `RA/Content/Enemy/Effects/`에는 머티리얼과 텍스처만 있고 Niagara 시스템이 없다. VFX는 3번 후보가 필요하다.
    - 참고 용량: InfinityBlade 약 607MB, Enemy 약 18MB, Spider 약 4MB.
- 확인하지 못한 것:
    - 모든 후보의 **다운로드 용량**: Fab 상세 페이지에 나오지 않는다. Unity 패키지 용량이 보인 3개만 적었다. 받을 때 Fab 라이브러리나 런처에서 확인해야 한다. 큰 용량 의심(⚠): Old Mine, Soul: Cave, KHS Lava Tube, Niagara Examples Pack.
    - UE 버전이 표시되지 않은 것: Soul: Cave, DEMO Low Poly Mining Pack, Icelandic Porous Rock, Beast Trophies, Magic Spells, Shields.
    - 5.8 상한이 표시되지 않은 것: Niagara Examples Pack(5.7), Fire & Explosion(5.7), Basic Shield(5.7), Sword SFX(5.6), Caves and Dungeons(5.6), Stylized Crystal(5.7), KHS(5.7), Dragonfly(5.4). 상위 버전에서 열면 보통 변환되지만 실제로 열어 보지는 않았다.
    - Realistic Starter VFX Pack Vol 2: 라이선스 드롭다운이 "From free"로만 보여 무료 등급 이름은 확인하지 못했다.
    - Cinematic Dragonfly: 구운 애니메이션 클립 목록.
    - 성인 콘텐츠라 로그인해야 열리는 페이지 2개(Alien Spider Head Monster (Free), Palestine's Scorched Spear): 비로그인 원칙에 따라 열지 않았다.
    - 기한부 무료인 Modular Subway Tunnels는 **2026-12-15 23:59에 끝난다.** 쓰려면 그 전에 받아야 한다.
