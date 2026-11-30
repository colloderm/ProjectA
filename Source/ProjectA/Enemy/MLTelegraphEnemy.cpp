// 프로젝트 설정의 Description 페이지에서 저작권 고지를 작성하세요.

#include "MLTelegraphEnemy.h"

#include "Enemy/MLEnemySubsystem.h"
#include "TimerManager.h"

void AMLTelegraphEnemy::OnPoolSpawned(int32 InEnemyIndex, bool bInElite)
{
	OnPoolDespawned(); // 재사용된 액터: 이전 생애의 타이머·예고 정리
	EnemyIndex = InEnemyIndex;
	bElite = bInElite;
	GetWorldTimerManager().SetTimer(AttackTimerHandle, this, &AMLTelegraphEnemy::TryAttack, RetrySeconds + FMath::FRandRange(0.f, FirstAttackDelayMax), false);
}

void AMLTelegraphEnemy::OnPoolDespawned()
{
	// MLVerify(M9-6b): 다음 마일스톤에서 제거
	if (bArmed && AttackType == EMLTelegraphAttack::Explode)
	{
		UE_LOG(LogTemp, Display, TEXT("[MLVerify] Bomb: removed while armed (no explosion)"));
	}

	GetWorldTimerManager().ClearTimer(AttackTimerHandle);
	HideTelegraph(); // 예고 중에 죽으면 공격 취소
	bArmed = false;
	EnemyIndex = INDEX_NONE;
}

bool AMLTelegraphEnemy::IsSelfActive(const UMLEnemySubsystem* EnemySub) const
{
	return EnemySub && EnemySub->IsEnemyActive(EnemyIndex) && EnemySub->GetEnemyActor(EnemyIndex) == this;
}

void AMLTelegraphEnemy::TryAttack()
{
	UMLEnemySubsystem* EnemySub = GetEnemySubsystem();
	if (!IsSelfActive(EnemySub)) return;

	FVector HeroLoc;
	if (!GetHeroLocation(HeroLoc) || FVector::Dist2D(HeroLoc, GetActorLocation()) > TriggerRange)
	{
		GetWorldTimerManager().SetTimer(AttackTimerHandle, this, &AMLTelegraphEnemy::TryAttack, RetrySeconds, false);
		return;
	}

	EnemySub->SetEnemyRooted(EnemyIndex, true);
	bArmed = true;
	AttackOrigin = GetActorLocation();
	const FVector FloorOffset(0.f, 0.f, TelegraphZOffset);
	if (AttackType == EMLTelegraphAttack::Arrow)
	{
		AttackDir = (HeroLoc - AttackOrigin).GetSafeNormal2D();
		if (AttackDir.IsNearlyZero()) AttackDir = GetActorForwardVector().GetSafeNormal2D();
		ShowTelegraph(TelegraphClass, AttackOrigin + FloorOffset + AttackDir * (ArrowLength * 0.5f), AttackDir.Rotation(),
			FVector(ArrowLength / 100.f, ArrowWidth / 100.f, 1.f)); // 엔진 평면 = 100 × 100
	}
	else
	{
		const float Diameter = ExplodeRadius * 2.f / 100.f;
		ShowTelegraph(TelegraphClass, AttackOrigin + FloorOffset, FRotator::ZeroRotator, FVector(Diameter, Diameter, 1.f));
	}

	GetWorldTimerManager().SetTimer(AttackTimerHandle, this, &AMLTelegraphEnemy::ExecuteAttack, TelegraphSeconds, false);
}

void AMLTelegraphEnemy::ExecuteAttack()
{
	HideTelegraph();
	bArmed = false;
	UMLEnemySubsystem* EnemySub = GetEnemySubsystem();
	if (!IsSelfActive(EnemySub)) return;

	FVector HeroLoc;
	const bool bHit = GetHeroLocation(HeroLoc) && IsHit(HeroLoc);
	if (bHit) EnemySub->DamageHero(AttackDamage * (bElite ? EliteDamageMult : 1.f));

	if (AttackType == EMLTelegraphAttack::Explode)
	{
		// MLVerify(M9-6b): 다음 마일스톤에서 제거
		UE_LOG(LogTemp, Display, TEXT("[MLVerify] Bomb: exploded hit=%d elite=%d"), bHit ? 1 : 0, bElite ? 1 : 0);
		EnemySub->ExplodeEnemy(EnemyIndex); // OnPoolDespawned가 다시 불림
		return;
	}

	// MLVerify(M9-6b): 다음 마일스톤에서 제거
	UE_LOG(LogTemp, Display, TEXT("[MLVerify] Arrow: hit=%d elite=%d"), bHit ? 1 : 0, bElite ? 1 : 0);
	EnemySub->SetEnemyRooted(EnemyIndex, false);
	GetWorldTimerManager().SetTimer(AttackTimerHandle, this, &AMLTelegraphEnemy::TryAttack, AttackGap + FMath::FRandRange(0.f, AttackGapRandom), false);
}

bool AMLTelegraphEnemy::IsHit(const FVector& HeroLoc) const
{
	const FVector Offset = (HeroLoc - AttackOrigin) * FVector(1.f, 1.f, 0.f);
	if (AttackType == EMLTelegraphAttack::Arrow)
	{
		const float Along = FVector::DotProduct(Offset, AttackDir);
		const float Side = (Offset - AttackDir * Along).Size();
		return Along >= 0.f && Along <= ArrowLength && Side <= ArrowWidth * 0.5f;
	}
	return Offset.Size() <= ExplodeRadius;
}
