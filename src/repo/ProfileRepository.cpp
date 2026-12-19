#include "repo/ProfileRepository.h"

#include "core/AppEvents.h"
#include "core/DatabaseManager.h"

using namespace fb;

Profile ProfileRepository::get(qint64 userId)
{
    Profile p;
    p.userId = userId;
    DbQuery q(QStringLiteral(
        "SELECT full_name, sex, birth_date, height_cm, weight_kg, activity_level, goal, "
        "target_weight_kg, weekly_pace_kg, calorie_target, water_target_ml, workouts_per_week "
        "FROM profiles WHERE user_id = ?"));
    q.bind(userId);
    if (q.exec() && q.next()) {
        p.fullName = q.str(0);
        p.sex = fb::sexFromDb(q.str(1));
        p.birthDate = q.date(2);
        p.heightCm = q.toDouble(3);
        p.weightKg = q.toDouble(4);
        p.activity = fb::activityFromDb(q.str(5));
        p.goal = fb::goalFromDb(q.str(6));
        p.targetWeightKg = q.toDouble(7);
        p.weeklyPaceKg = q.toDouble(8);
        p.calorieTarget = q.toInt(9);
        p.waterTargetMl = q.toInt(10);
        p.workoutsPerWeek = q.toInt(11);
    }
    return p;
}

bool ProfileRepository::save(const Profile &p)
{
    DbQuery q(QStringLiteral(
        "UPDATE profiles SET full_name=?, sex=?, birth_date=?, height_cm=?, weight_kg=?, "
        "activity_level=?, goal=?, target_weight_kg=?, weekly_pace_kg=?, calorie_target=?, "
        "water_target_ml=?, workouts_per_week=?, updated_at=? WHERE user_id=?"));
    q.bind(p.fullName.trimmed()).bind(fb::toDb(p.sex)).bind(p.birthDate)
        .bind(p.heightCm).bind(p.weightKg).bind(fb::toDb(p.activity)).bind(fb::toDb(p.goal))
        .bind(p.targetWeightKg).bind(p.weeklyPaceKg).bind(p.calorieTarget)
        .bind(p.waterTargetMl).bind(p.workoutsPerWeek).bind(fb::db::nowIso()).bind(p.userId);
    if (!q.exec() || q.rowsAffected() != 1)
        return false;
    AppEvents::instance().notify(Domain::Profile);
    return true;
}
