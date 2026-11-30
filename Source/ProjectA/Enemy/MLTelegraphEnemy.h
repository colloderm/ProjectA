// 프로젝트 설정의 Description 페이지에서 저작권 고지를 작성하세요.

#pragma once

#include "CoreMinimal.h"
#include "Enemy/MLEnemyActor.h"
#include "MLTelegraphEnemy.generated.h"

UENUM()
enum class EMLTelegraphAttack : uint8
{
	Arrow,   // 해골 궁수: 영웅 방향 직선, 반복
	Explode  // 폭탄 고블린: 자기 주변 원, 한 번 터지고 사망
};

// design §6.5 예고 공격 일반 적 (M9-6b). 풀링된 적이라 망령처럼 판정 직전에 자기 칸이 아직 살아 있는지 확인.
UCLASS()
class PROJECTA_API AMLTelegraphEnemy : public AMLEnemyActor
{
	GENERATED_BODY()

public:
	virtual void OnPoolSpawned(int32 InEnemyIndex, bool bInElite) override;
	virtual void OnPoolDespawned() override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Attack")
	EMLTelegraphAttack AttackType = EMLTelegraphAttack::Arrow;

	// 화살 = BP_Telegraph_Line, 자폭 = BP_Telegraph_Circle
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Attack")
	TSubclassOf<AMLSkillVisualActor> TelegraphClass;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Attack", meta = (ClampMin = "0.2"))
	float TelegraphSeconds = 1.f;

	// 영웅이 이 거리(2D) 안에 있으면 예고 시작. 화살 = 사거리, 자폭 = 점화 거리
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Attack", meta = (ClampMin = "0"))
	float TriggerRange = 1200.f;

	// 구역 배율은 적 서브시스템이 적용, 엘리트는 ×EliteDamageMult
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Attack", meta = (ClampMin = "0"))
	float AttackDamage = 10.f;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Attack|Arrow")
	float ArrowLength = 1200.f;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Attack|Arrow")
	float ArrowWidth = 100.f;

	// 쏜 뒤 다음 예고까지 AttackGap + 0~AttackGapRandom초
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Attack|Arrow", meta = (ClampMin = "0.2"))
	float AttackGap = 3.f;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Attack|Arrow", meta = (ClampMin = "0"))
	float AttackGapRandom = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Attack|Explode")
	float ExplodeRadius = 300.f;

private:
	void TryAttack();
	void ExecuteAttack();
	bool IsSelfActive(const UMLEnemySubsystem* EnemySub) const;
	bool IsHit(const FVector& HeroLoc) const;

	FTimerHandle AttackTimerHandle;
	FVector AttackOrigin = FVector::ZeroVector;
	FVector AttackDir = FVector::ForwardVector; // 화살
	int32 EnemyIndex = INDEX_NONE;
	bool bElite = false;
	bool bArmed = false; // 예고 중

	static constexpr float RetrySeconds = 0.2f;       // 사거리 밖: 다가가며 다시 확인
	static constexpr float FirstAttackDelayMax = 1.f; // 여러 마리가 동시에 쏘지 않게
	static constexpr float EliteDamageMult = 2.f;     // 엘리트 접촉 피해와 같은 배율
};
