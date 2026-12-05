# ImageProcessor

외부 라이브러리 없이 C++17 STL만으로 만든 24비트 BMP 이미지 처리 CLI입니다.
필터 하나를 적용하거나, 여러 필터를 순서대로 이어 붙인 파이프라인을 실행할 수 있습니다.

## 특히 신경 쓴 부분

DirectX 11로 디퍼드 렌더링 기반 게임 엔진의 렌더링 파이프라인을 구축한 경험을 바탕으로, 두 가지 관점을 이 과제에도 적용했습니다.

### 확장하기 쉬운 구조

필터를 추가하거나 바꿀 때 기존 코드를 최소한으로 건드리도록 필터 계층을 설계했습니다.

- 모든 필터는 `FilterBase`를 상속해 알고리즘만 구현합니다. → [2.1](#21-필터-구조)
- 새 필터는 팩토리 등록 테이블에 한 줄만 추가하면 CLI에서 쓸 수 있습니다. → [2.2](#22-팩토리와-등록-테이블)
- 파이프라인은 필터를 하나씩 추가하는 구조라, 정렬된 vector로 바꿔 실시간 편집이 가능한 구조로 확장하기 쉽습니다. → [1.6](#16-필터-파이프라인-고급)

### 측정하고 개선한 성능

실시간 렌더링에 익숙해서 연산 비용에 더 민감하게 접근했습니다. 단계별 처리 시간을 출력해 측정하고, 병목을 줄였습니다.

- 블러·적응형 이진화는 이동 합과 적분 영상으로, 커널이 커져도 픽셀당 연산량이 같습니다. → [1.3](#13-adaptive-threshold-적응형-이진화), [1.5](#15-convolution-박스-블러--샤프닝)
- 밝기·대비는 256칸 LUT로 미리 계산해 픽셀마다 조회만 합니다. → [1.4](#14-brightness--contrast)
- 컨볼루션은 원본 복사 없이 제자리에서 처리합니다. → [1.5](#15-convolution-박스-블러--샤프닝)
- 최적화 결과는 참조 구현과 바이트 단위로 같음을 테스트로 확인합니다. → [5](#5-테스트)

---

## 1. 구현 항목

### 1.1 Grayscale

ITU-R BT.601 가중치(0.299, 0.587, 0.114)로 luma를 구해 세 채널에 똑같이 씁니다.

> 실수 대신 2^14배 고정소수점 정수 계수를 씁니다. 계수 합이 정확히 16384라 흰색(255)이 255로 유지됩니다.

- 필터: [FilterGrayscale.cpp](ImageProcessor/FilterGrayscale.cpp)
- luma 계산: [PixelUtils.h#L20-L48](ImageProcessor/PixelUtils.h#L20-L48)

### 1.2 Threshold (전역 이진화)

luma가 기준값보다 크면 흰색, 아니면 검은색으로 바꿉니다. 기준값 기본은 90이고 0\~255만 허용합니다.

- 필터: [FilterThreshold.cpp](ImageProcessor/FilterThreshold.cpp)

### 1.3 Adaptive Threshold (적응형 이진화)

픽셀마다 주변 `blockSize × blockSize` 창의 평균 밝기에서 `offset`을 뺀 값을 기준으로 이진화합니다.

> 조명이 고르지 않은 문서 사진에서 전역 Threshold의 품질이 나빠 추가했습니다.
> 적분 영상(Integral Image)으로 창의 합을 O(1)에 구하므로 블록 크기와 무관하게 빠릅니다.

**측정**: 블록 3\~151에서 모두 약 0.33 ms, 같은 규칙의 단순 구현 대비 블록 29에서 약 38배 빠릅니다. (384×191 텍스트 이미지, Release)

- 적분 영상 생성: [FilterAdaptiveThreshold.cpp#L42-L72](ImageProcessor/FilterAdaptiveThreshold.cpp#L42-L72)
- 이진화 루프: [FilterAdaptiveThreshold.cpp#L88-L123](ImageProcessor/FilterAdaptiveThreshold.cpp#L88-L123)

### 1.4 Brightness / Contrast

`출력 = (입력 − 128) × contrast% + 128 + brightness`로 밝기와 대비를 조절합니다. 결과는 0\~255로 자릅니다.

> 입력 값이 256가지뿐이라 생성 시점에 LUT를 만들어 두고, 픽셀마다 조회만 합니다.

- LUT 생성: [FilterBrightnessContrast.cpp#L38-L56](ImageProcessor/FilterBrightnessContrast.cpp#L38-L56)
- 적용: [FilterBrightnessContrast.cpp#L58-L73](ImageProcessor/FilterBrightnessContrast.cpp#L58-L73)

### 1.5 Convolution (박스 블러 / 샤프닝)

같은 박스 커널로 블러와 언샤프 마스크 샤프닝을 함께 제공합니다.

- **블러**: k×k 박스 평균
- **샤프닝**: `원본 + amount% × (원본 − 블러)`

> 가로 → 세로로 나눈 이동 합(separable running sum)이라 픽셀당 연산량이 커널 크기와 무관합니다.
> 원본 복사 없이 제자리(in-place)로 처리하고, 반올림은 마지막에 한 번만 합니다.

**측정**: 커널 3\~101에서 블러는 약 0.6 ms로 일정하고, 같은 규칙의 단순 구현 대비 커널 31에서 약 80배 빠릅니다. (384×191 텍스트 이미지, Release)

- 이동 합 박스 필터: [FilterConvolution.cpp#L44-L139](ImageProcessor/FilterConvolution.cpp#L44-L139)
- 블러·샤프닝 분기: [FilterConvolution.cpp#L169-L198](ImageProcessor/FilterConvolution.cpp#L169-L198)

### 1.6 필터 파이프라인 (고급)

`--pipeline "a, b:1, c"`처럼 쉼표로 나열한 필터를 순서대로 적용하고, 단계별 처리 시간을 출력합니다.

> 모든 필터 명세를 이미지 로드 **전에** 검증하므로, 잘못된 명세는 파일을 읽기 전에 실패합니다.

**확장 방향**: 지금은 추가 순서대로 보관하는 `vector<unique_ptr<FilterBase>>`입니다.
순서 키 기반 정렬된 vector로 바꾸면 필터 삽입·삭제·순서 변경을 실시간으로 할 수 있습니다.

- 명세 분리: [CommandLineParser.cpp#L36-L55](ImageProcessor/CommandLineParser.cpp#L36-L55)
- 실행·시간 측정: [FilterPipeline.cpp#L26-L48](ImageProcessor/FilterPipeline.cpp#L26-L48)
- 전체 흐름: [main.cpp#L19-L43](ImageProcessor/main.cpp#L19-L43)

---

## 2. 설계

### 2.1 필터 구조

모든 필터는 [FilterBase](ImageProcessor/FilterBase.h)를 상속해 `name()`과 `applyImplementation()`만 구현합니다.

> 공개 진입점 `apply()`가 빈 이미지 검사를 공통으로 처리한 뒤 파생 필터를 호출합니다. → [FilterBase.cpp](ImageProcessor/FilterBase.cpp)

### 2.2 팩토리와 등록 테이블

`"이름:파라미터:..."` 문자열을 `:`로 나눠 등록 테이블에서 생성 함수를 찾습니다.

> 새 필터는 생성 함수 하나를 만들고 테이블에 한 줄만 추가하면 됩니다.

- 등록 테이블: [FilterFactory.cpp#L123-L135](ImageProcessor/FilterFactory.cpp#L123-L135)
- 파라미터 검증: [FilterFactory.cpp#L45-L74](ImageProcessor/FilterFactory.cpp#L45-L74)

### 2.3 예외 타입 추가

기존 `BmpParseError`에 필터·인자 오류용 예외를 추가해, `main()`에서 오류 종류별로 다른 종료 코드를 돌려줍니다.

| 예외 | 원인 | 종료 코드 | 비고 |
|---|---|---|---|
| `ArgumentError` | 인자 누락·형식 오류 (사용법도 출력) | 4 | 추가 |
| `FilterError` | 알 수 없는 필터, 파라미터 범위 오류 | 3 | 추가 |
| `BmpParseError` | 파일 열기 실패, 지원하지 않는 포맷 | 2 | 기존 |
| 기타 | 예상하지 못한 오류 | 1 | 기존 |

- 예외 정의: [Exceptions.h](ImageProcessor/Exceptions.h)
- 분기 처리: [main.cpp#L45-L61](ImageProcessor/main.cpp#L45-L61)

---

## 3. 사용법

### 3.1 옵션

| 옵션 | 설명 |
|---|---|
| `-i, --input <path>` | 입력 BMP (24비트, 무압축) |
| `-o, --output <path>` | 출력 BMP |
| `-f, --filter <spec>` | 필터 1개 |
| `-p, --pipeline <specs>` | 쉼표로 구분한 필터 여러 개 (순서대로 적용) |

> `--filter`와 `--pipeline`은 둘 중 하나만 지정합니다.

### 3.2 필터 명세

| 명세 | 파라미터 (기본값) |
|---|---|
| `grayscale` | 없음 |
| `threshold[:value]` | value 0\~255 (90) |
| `adaptive[:blockSize[:offset]]` | blockSize 홀수 ≥ 3 (31), offset 0\~255 (10) |
| `brightness[:brightness[:contrast]]` | brightness −255\~255 (0), contrast % 0\~500 (100) |
| `convolution[:kernel]` | kernel 홀수 ≥ 1 (3) |
| `sharpen[:amount[:kernel]]` | amount % 0\~1000 (100), kernel 홀수 ≥ 3 (3) |

### 3.3 실행 예시

```powershell
# Grayscale 변환
.\x64\Release\ImageProcessor.exe -i .\Resource\1_astronaut.bmp -o .\output\astronaut_gray.bmp -f grayscale
```

```powershell
# 밝기 +30, 대비 150%
.\x64\Release\ImageProcessor.exe -i .\Resource\2_coffee.bmp -o .\output\coffee_bc.bmp -f brightness:30:150
```

```powershell
# 문서 이진화 파이프라인 (저해상도 텍스트)
.\x64\Release\ImageProcessor.exe -i .\Resource\4_text_page.bmp -o .\output\text_page.bmp -p "grayscale, adaptive:29:15"
```

```powershell
# 문서 이진화 파이프라인 (고해상도 폰 사진: 블러로 종이 결 제거)
.\x64\Release\ImageProcessor.exe -i .\Resource\5_mybook.bmp -o .\output\mybook.bmp -p "grayscale, convolution:5, adaptive:151:15"
```

---

## 4. 결과

필터별 결과는 [output](output) 폴더에 있습니다.
문서 이진화 파라미터 튜닝 과정과 이미지별 최적 파이프라인은 [output/Pipeline/README.md](output/Pipeline/README.md)에 정리했습니다.

> 요약: offset(C)은 15가 가장 안정적이고, 블록 크기는 글자 높이의 약 2\~3배가 적당했습니다.

---

## 5. 테스트

외부 라이브러리 없이 STL만으로 만든 작은 테스트 프레임워크로 50개 단위 테스트를 작성했습니다.

### 5.1 구성

| 파일 | 대상 | 주요 검사 |
|---|---|---|
| [TestPixelFilters.cpp](Tests/TestPixelFilters.cpp) | Grayscale, Threshold, Brightness/Contrast | luma 값, 임계값 경계, 클램핑, 파라미터 범위 |
| [TestWindowFilters.cpp](Tests/TestWindowFilters.cpp) | Adaptive Threshold, Convolution | 가장자리 처리, 이미지보다 큰 커널, 참조 구현과 비교 |
| [TestPipeline.cpp](Tests/TestPipeline.cpp) | Factory, CLI 파서, Pipeline | 명세 파싱, 잘못된 입력 거부, 적용 순서 |

> 최적화한 필터(적분 영상, 이동 합)는 창을 매번 다시 더하는 단순 참조 구현과 **바이트 단위로** 비교해, 속도만 빠르고 결과가 틀리지 않음을 확인합니다.

### 5.2 실행

```powershell
.\x64\Release\ImageProcessorTests.exe
```

> 특정 묶음만 실행할 수도 있습니다. (예: `ImageProcessorTests.exe FilterFactory`)
