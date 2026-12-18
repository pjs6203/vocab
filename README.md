# vocab
vocabulary practice

## Vocab 1.4.1

iPhone과 iPad에서 쓰는 Objective-C 및 UIKit 기반 단어장입니다. 가져온 세트를 검색하고 즐겨찾기로 정리하거나, 범위와 문항 수를 지정해 4지선다 퀴즈를 풀 수 있습니다.

### 처음 실행할 때

저장소에는 단어장, 예문 데이터베이스, Quizlet 원본, 개인 즐겨찾기 및 설치 파일이 포함되어 있지 않습니다. 기본 빌드는 빈 단어장으로 시작합니다.

1. 앱에서 **설정 → Quizlet 가져오기**를 엽니다.
2. 단어와 뜻을 탭으로, 카드를 줄바꿈으로 구분한 UTF-8 텍스트를 붙여넣거나 파일을 선택합니다. 여러 세트를 한 번에 옮길 때는 브라우저에서 `Quizlet-to-Vocab.html`을 열어 묶음 파일을 만들 수 있습니다.
3. 미리보기를 확인한 뒤 가져옵니다. **전체 교재 → 내 세트**에서 다시 열 수 있습니다. 퀴즈에는 서로 구분되는 보기 네 개를 구성할 수 있는 세트가 필요합니다.

개인 서버 주소는 제외했으며 네트워크 동기화는 기본적으로 꺼져 있습니다. 가져온 세트와 즐겨찾기는 기기에 저장됩니다. 설치 시 기존 앱의 데이터 컨테이너와 분리해 사용하는 것을 권장합니다.

### 빌드와 검증

macOS에서는 Xcode와 iPhoneOS SDK, Python 3 및 Pillow가 필요합니다. 자동 검사에는 C 컴파일러와 Node.js도 사용합니다.

```sh
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install Pillow
python3 package.py
python3 verify.py
```

Linux에서 교차 빌드하는 경우 Zig와 Mach-O용 LLVM 링커를 설치하고 컴파일러 경로를 지정합니다.

```sh
ZIG=zig LD64=ld64.lld python3 package.py
python3 verify.py
```

결과물은 `dist/`에 생성됩니다. 대상은 iOS 16 이상 arm64입니다. 빌드 스크립트는 임시 서명을 적용하며 일반 기기 설치에는 배포 환경에 적합한 서명이 필요합니다.

### 선택 사항

- 기본 단어장을 직접 구성하려면 로컬의 `Assets/vocab.json`을 사용합니다. 필요한 구조는 `prepare.py`의 `make()`에 정의되어 있습니다. 파일이 없어도 빌드됩니다.
- `VOCAB_QUIZLET_ZIP`과 `VOCAB_RESTORE`는 개인용 빌드에만 사용하는 선택 입력입니다. 설정한 경우 생성된 설치 파일에 개인 자료가 들어갑니다.
- Pretendard 글꼴의 라이선스는 [Pretendard-LICENSE.txt](Assets/Pretendard-LICENSE.txt)에 있습니다.
