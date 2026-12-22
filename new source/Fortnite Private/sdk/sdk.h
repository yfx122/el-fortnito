#pragma once
#include <algorithm>
#include <d3d9.h>
#include <vector>
#include <numbers>
#include <immintrin.h>
#include "offsets.h"
#include "../driver/driver.hpp"
#include <mutex>
#include <shared_mutex>
#include <iostream>
#include <chrono>
#include <cmath>
#define M_PI 3.14159265358979323846264338327950288419716939937510



class FRotator {
public:
	float m_pitch;
	float m_yaw;
	float m_roll;

	FRotator() : m_pitch(0), m_yaw(0), m_roll(0) {}
	FRotator(float pitch, float yaw, float roll)
		: m_pitch(pitch), m_yaw(yaw), m_roll(roll) {
	}
};

inline int width = GetSystemMetrics(SM_CXSCREEN);
inline int height = GetSystemMetrics(SM_CYSCREEN);
inline int screen_center_x1 = width / 2;
inline int screen_center_y1 = height / 2;

class Vector2
{
public:
	Vector2() : x(0.f), y(0.f) {}
	Vector2(double _x, double _y) : x(_x), y(_y) {}
	~Vector2() {}
	double x, y;
};
class Vector3
{
public:
	Vector3() : x(0.f), y(0.f), z(0.f) {}
	Vector3(double _x, double _y, double _z) : x(_x), y(_y), z(_z) {}
	~Vector3() {}

	double x, y, z;

	inline double dot(Vector3 v) { return x * v.x + y * v.y + z * v.z; }

	inline double distance(Vector3 v) const { return double(sqrtf(powf(v.x - x, 2.0) + powf(v.y - y, 2.0) + powf(v.z - z, 2.0))); }

	Vector3 operator-(Vector3 v) {
		return Vector3(x - v.x, y - v.y, z - v.z);
	}

	float Length() const {
		return sqrtf(static_cast<float>(x * x + y * y + z * z));
	}
};

struct Camera {
	Vector3 location;
	Vector3 rotation;
	float fov;
};

struct FRotatorD { double pitch, yaw, roll; };

struct FQuat { double x, y, z, w; };
struct FTransform
{
	FQuat rotation;
	Vector3 translation;
	uint8_t pad1c[0x8];
	Vector3 scale3d;
	uint8_t pad2c[0x8];

	D3DMATRIX to_matrix_with_scale()
	{
		D3DMATRIX m{};

		const Vector3 Scale
		(
			(scale3d.x == 0.0) ? 1.0 : scale3d.x,
			(scale3d.y == 0.0) ? 1.0 : scale3d.y,
			(scale3d.z == 0.0) ? 1.0 : scale3d.z
		);

		const double x2 = rotation.x + rotation.x;
		const double y2 = rotation.y + rotation.y;
		const double z2 = rotation.z + rotation.z;
		const double xx2 = rotation.x * x2;
		const double yy2 = rotation.y * y2;
		const double zz2 = rotation.z * z2;
		const double yz2 = rotation.y * z2;
		const double wx2 = rotation.w * x2;
		const double xy2 = rotation.x * y2;
		const double wz2 = rotation.w * z2;
		const double xz2 = rotation.x * z2;
		const double wy2 = rotation.w * y2;

		m._41 = translation.x;
		m._42 = translation.y;
		m._43 = translation.z;
		m._11 = (1.0f - (yy2 + zz2)) * Scale.x;
		m._22 = (1.0f - (xx2 + zz2)) * Scale.y;
		m._33 = (1.0f - (xx2 + yy2)) * Scale.z;
		m._32 = (yz2 - wx2) * Scale.z;
		m._23 = (yz2 + wx2) * Scale.y;
		m._21 = (xy2 - wz2) * Scale.y;
		m._12 = (xy2 + wz2) * Scale.x;
		m._31 = (xz2 + wy2) * Scale.z;
		m._13 = (xz2 - wy2) * Scale.x;
		m._14 = 0.0f;
		m._24 = 0.0f;
		m._34 = 0.0f;
		m._44 = 1.0f;

		return m;
	}
};

inline D3DMATRIX matrix_multiplication(D3DMATRIX pm1, D3DMATRIX pm2)
{
	D3DMATRIX pout{};
	pout._11 = pm1._11 * pm2._11 + pm1._12 * pm2._21 + pm1._13 * pm2._31 + pm1._14 * pm2._41;
	pout._12 = pm1._11 * pm2._12 + pm1._12 * pm2._22 + pm1._13 * pm2._32 + pm1._14 * pm2._42;
	pout._13 = pm1._11 * pm2._13 + pm1._12 * pm2._23 + pm1._13 * pm2._33 + pm1._14 * pm2._43;
	pout._14 = pm1._11 * pm2._14 + pm1._12 * pm2._24 + pm1._13 * pm2._34 + pm1._14 * pm2._44;
	pout._21 = pm1._21 * pm2._11 + pm1._22 * pm2._21 + pm1._23 * pm2._31 + pm1._24 * pm2._41;
	pout._22 = pm1._21 * pm2._12 + pm1._22 * pm2._22 + pm1._23 * pm2._32 + pm1._24 * pm2._42;
	pout._23 = pm1._21 * pm2._13 + pm1._22 * pm2._23 + pm1._23 * pm2._33 + pm1._24 * pm2._43;
	pout._24 = pm1._21 * pm2._14 + pm1._22 * pm2._24 + pm1._23 * pm2._34 + pm1._24 * pm2._44;
	pout._31 = pm1._31 * pm2._11 + pm1._32 * pm2._21 + pm1._33 * pm2._31 + pm1._34 * pm2._41;
	pout._32 = pm1._31 * pm2._12 + pm1._32 * pm2._22 + pm1._33 * pm2._32 + pm1._34 * pm2._42;
	pout._33 = pm1._31 * pm2._13 + pm1._32 * pm2._23 + pm1._33 * pm2._33 + pm1._34 * pm2._43;
	pout._34 = pm1._31 * pm2._14 + pm1._32 * pm2._24 + pm1._33 * pm2._34 + pm1._34 * pm2._44;
	pout._41 = pm1._41 * pm2._11 + pm1._42 * pm2._21 + pm1._43 * pm2._31 + pm1._44 * pm2._41;
	pout._42 = pm1._41 * pm2._12 + pm1._42 * pm2._22 + pm1._43 * pm2._32 + pm1._44 * pm2._42;
	pout._43 = pm1._41 * pm2._13 + pm1._42 * pm2._23 + pm1._43 * pm2._33 + pm1._44 * pm2._43;
	pout._44 = pm1._41 * pm2._14 + pm1._42 * pm2._24 + pm1._43 * pm2._34 + pm1._44 * pm2._44;
	return pout;
}

inline D3DMATRIX to_matrix(Vector3 rot, Vector3 origin = Vector3(0, 0, 0))
{
	float radpitch = (rot.x * M_PI / 180);
	float radyaw = (rot.y * M_PI / 180);
	float radroll = (rot.z * M_PI / 180);
	float sp = sinf(radpitch);
	float cp = cosf(radpitch);
	float sy = sinf(radyaw);
	float cy = cosf(radyaw);
	float sr = sinf(radroll);
	float cr = cosf(radroll);
	D3DMATRIX matrix{};
	matrix.m[0][0] = cp * cy;
	matrix.m[0][1] = cp * sy;
	matrix.m[0][2] = sp;
	matrix.m[0][3] = 0.f;
	matrix.m[1][0] = sr * sp * cy - cr * sy;
	matrix.m[1][1] = sr * sp * sy + cr * cy;
	matrix.m[1][2] = -sr * cp;
	matrix.m[1][3] = 0.f;
	matrix.m[2][0] = -(cr * sp * cy + sr * sy);
	matrix.m[2][1] = cy * sr - cr * sp * sy;
	matrix.m[2][2] = cr * cp;
	matrix.m[2][3] = 0.f;
	matrix.m[3][0] = origin.x;
	matrix.m[3][1] = origin.y;
	matrix.m[3][2] = origin.z;
	matrix.m[3][3] = 1.f;
	return matrix;
}



namespace cache {
	inline uintptr_t uworld;
	inline uintptr_t pawn_private;
	inline uintptr_t game_instance;
	inline uintptr_t health_set;
	inline Vector2 target;
	inline uintptr_t target_entity;
	inline uintptr_t local_players;
	inline uintptr_t player_controller;
	inline uintptr_t local_pawn;
	inline uintptr_t root_component;
	inline uintptr_t player_state;
	inline Vector3 relative_location;
	inline Vector3 plocaldistance;
	inline Vector3 localRelativeLocation;
	inline uintptr_t closest_pawn;
	inline int my_team_id;
	inline uintptr_t game_state;
	inline uintptr_t player_array;
	inline int player_count;
	inline float closest_distance;
	inline uintptr_t closest_mesh;
	inline Vector2 closest_mesh_line;
	inline float health;
	inline uintptr_t closest_aactor;
	inline uintptr_t current_weapon;
	inline uintptr_t persistent_level;
	inline uintptr_t actor_root;
	inline float speed;
	inline float pred_distance;
	inline Vector3 velocity;
	inline float gravity;
	inline Camera local_camera;
	inline Vector3 hitbox;
	inline float distance;


}
class structs
{
public:

	
	
	uintptr_t WeaponData;
	uintptr_t UWorld;
	uintptr_t GameInstance;
	uintptr_t GameState;
	uintptr_t LocalPlayer;
	uintptr_t AcknownledgedPawn;
	uintptr_t PlayerState;
	Vector3 relative_location;
	uintptr_t PlayerController;
	uintptr_t RootComponent;
	uintptr_t Mesh;
	uintptr_t PlayerArray;
	uintptr_t LocalWeapon;
	uintptr_t LocalVehicle;
	uintptr_t target_entity;
	uintptr_t pawnprivate;

	int32_t
		AmmoCount;

	int
		TeamIndex,
		PlayerArraySize;


}; inline structs CachePointers;


inline double RadiansToDegrees(double dRadians)
{
	return dRadians * (180.0 / M_PI);
}
struct smat4_f64 {
	__m256d col0, col1, col2, col3;

	struct vec4d { double x, y, z, w; };

	vec4d transform(const Vector3& v) const noexcept {
		const __m256d vx = _mm256_set1_pd(v.x);
		const __m256d vy = _mm256_set1_pd(v.y);
		const __m256d vz = _mm256_set1_pd(v.z);

		__m256d result = _mm256_mul_pd(vx, col0);
		result = _mm256_fmadd_pd(vy, col1, result);
		result = _mm256_fmadd_pd(vz, col2, result);
		result = _mm256_add_pd(result, col3);

		vec4d out;
		_mm256_storeu_pd(reinterpret_cast<double*>(&out), result);
		return out;
	}
};

struct mat4_d64 {
	double m[4][4]{};

	smat4_f64 to_simd() const noexcept {
		return smat4_f64{
			_mm256_loadu_pd(&m[0][0]),
			_mm256_loadu_pd(&m[1][0]),
			_mm256_loadu_pd(&m[2][0]),
			_mm256_loadu_pd(&m[3][0])
		};
	}
};


struct world_cached_view_info {
	mat4_d64 view_matrix;
	mat4_d64 projection_matrix;
	mat4_d64 view_projection_matrix;
	mat4_d64 view_to_world;
};

struct ue_tarray_header {
	uintptr_t Data;
	int32_t   Count;
	int32_t   Max;
};

inline smat4_f64 g_world_to_clip{};
inline uintptr_t g_view_info_offset = offsets::CachedViewInfo;


inline bool validate_view_info(uintptr_t data, Camera& out, smat4_f64& vp)
{
	auto info = mem::Read1<world_cached_view_info>(data);

	const double tx = info.view_to_world.m[3][0];
	const double ty = info.view_to_world.m[3][1];
	const double tz = info.view_to_world.m[3][2];
	if (!std::isfinite(tx) || !std::isfinite(ty) || !std::isfinite(tz)) return false;
	const double tlen = std::sqrt(tx * tx + ty * ty + tz * tz);
	if (tlen < 1.0 || tlen > 1e7) return false;

	const double p00 = info.projection_matrix.m[0][0];
	if (!std::isfinite(p00) || p00 == 0.0) return false;
	const double fov = 2.0 * std::atan(1.0 / p00) * (180.0 / M_PI);
	
	
	if (!std::isfinite(fov) || fov < 5.0 || fov > 170.0) return false;
	const double vp00 = info.view_projection_matrix.m[0][0];
	if (!std::isfinite(vp00) || vp00 == 0.0) return false;

	out.location = Vector3(tx, ty, tz);
	out.rotation.x = RadiansToDegrees(std::asin(std::clamp(info.view_to_world.m[0][2], -1.0, 1.0)));
	out.rotation.y = RadiansToDegrees(std::atan2(info.view_to_world.m[0][1], info.view_to_world.m[0][0]));
	out.rotation.z = 0.0;
	out.fov = static_cast<float>(fov);
	vp = info.view_projection_matrix.to_simd();
	return true;
}






inline bool probe_camera_offset(uintptr_t world)
{
	for (uintptr_t off = 0x178; off <= 0x190; off += 8) {
		const auto header = mem::Read1<ue_tarray_header>(world + off);
		if (header.Count < 1 || header.Count > 64) continue;
		if (header.Max < header.Count || header.Max > 1024) continue;
		if (!IsValidAddr(header.Data) || (header.Data & 0xF)) continue;

		Camera tmp{};
		smat4_f64 tmpvp{};
		if (!validate_view_info(header.Data, tmp, tmpvp)) continue;

		g_view_info_offset = off;
		return true;
	}
	return false;
}



inline Camera get_camera()
{
	static Camera last_valid{};
	static std::chrono::steady_clock::time_point last_probe{};
	static std::chrono::steady_clock::time_point last_header{};
	static uintptr_t cached_data = 0;

	if (!CachePointers.UWorld) return last_valid;

	const auto now = std::chrono::steady_clock::now();

	if (!cached_data || std::chrono::duration_cast<std::chrono::milliseconds>(now - last_header).count() > 1000) {
		last_header = now;
		auto header = mem::Read1<ue_tarray_header>(CachePointers.UWorld + g_view_info_offset);
		if (header.Count > 0 && header.Data && IsValidAddr(header.Data)) {
			cached_data = header.Data;
		} else if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_probe).count() > 2000) {
			last_probe = now;
			if (probe_camera_offset(CachePointers.UWorld)) {
				header = mem::Read1<ue_tarray_header>(CachePointers.UWorld + g_view_info_offset);
				if (header.Count > 0 && header.Data) cached_data = header.Data;
			}
		}
		
	}

	Camera vp{};
	if (cached_data && validate_view_info(cached_data, vp, g_world_to_clip)) {
		last_valid = vp;
		return vp;
	}

	return last_valid;
}

inline bool g_lobby_mode = false;




inline Camera get_lobby_camera()
{
	static Camera last_valid{};
	if (!CachePointers.PlayerController || !Driver::cr3_value) return last_valid;

	const uintptr_t cam_mgr = mem::Read1<uintptr_t>(CachePointers.PlayerController + offsets::PlayerCameraManager);
	if (!cam_mgr || !IsValidAddr(cam_mgr)) return last_valid;

	const uintptr_t pov = cam_mgr + 0x15A0 + 0x10;
	Camera vp{};
	vp.location = mem::Read1<Vector3>(pov);
	const FRotatorD rot = mem::Read1<FRotatorD>(pov + 0x18);
	vp.rotation = Vector3(rot.pitch, rot.yaw, rot.roll);
	vp.fov = mem::Read1<float>(pov + 0x30);
	if (vp.fov <= 0.0f || vp.fov > 180.0f) vp.fov = 80.0f;

	last_valid = vp;
	return vp;
}

inline Vector2 project_world_to_screen(Vector3 world_location)
{
	if (world_location.x == 0 && world_location.y == 0 && world_location.z == 0)
		return {};

	if (g_lobby_mode) {
		
		D3DMATRIX cam = to_matrix(cache::local_camera.rotation);
		Vector3 axis_x(cam.m[0][0], cam.m[0][1], cam.m[0][2]);
		Vector3 axis_y(cam.m[1][0], cam.m[1][1], cam.m[1][2]);
		Vector3 axis_z(cam.m[2][0], cam.m[2][1], cam.m[2][2]);
		Vector3 delta = world_location - cache::local_camera.location;
		Vector3 tv(delta.dot(axis_y), delta.dot(axis_z), delta.dot(axis_x));
		if (tv.z < 1.0f) return {};

		float fov = cache::local_camera.fov;
		if (fov <= 0.0f || fov >= 170.0f) fov = 80.0f;
		float tan_fov = tanf(fov * static_cast<float>(M_PI) / 360.0f);
		if (tan_fov == 0.0f) tan_fov = 1.0f;

		const double cx = screen_center_x1;
		const double cy = screen_center_y1;
		return Vector2(cx + tv.x * (cx / tan_fov) / tv.z,
		               cy - tv.y * (cx / tan_fov) / tv.z);
	}

	const auto clip = g_world_to_clip.transform(world_location);
	if (clip.w <= 0.0)
		return {};

	const auto rhw = 1.0 / clip.w;

	return Vector2(
		(clip.x * rhw + 1.0) * 0.5 * width,
		(1.0 - clip.y * rhw) * 0.5 * height
	);
}

inline uintptr_t g_component_offset = offsets::ComponentToWorld;
inline uintptr_t g_last_component_mesh = 0;




inline bool looks_like_world_transform(const FTransform& t)
{
	const Vector3 p(t.translation.x, t.translation.y, t.translation.z);
	if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) return false;
	if (p.Length() < 100.0) return false;

	const double q = std::sqrt(t.rotation.x * t.rotation.x + t.rotation.y * t.rotation.y +
	                           t.rotation.z * t.rotation.z + t.rotation.w * t.rotation.w);
	if (!std::isfinite(q) || q < 0.9 || q > 1.1) return false;

	const Camera& cam = cache::local_camera;
	if (cam.location.x == 0.0 && cam.location.y == 0.0 && cam.location.z == 0.0) return true;
	return cam.location.distance(p) < 200000.0;
}

inline void probe_component_offset(uintptr_t mesh)
{
	for (uintptr_t off = 0; off <= 0x800; off += 8) {
		auto t = mem::Read1<FTransform>(mesh + off);
		if (!looks_like_world_transform(t)) continue;
		g_component_offset = off;
		return;
	}
}

inline Vector3 getplayerbone(uintptr_t mesh, int bone_id)
{
	uintptr_t bone_array = mem::Read1<uintptr_t>(mesh + offsets::BoneArray);
	if (bone_array == 0) bone_array = mem::Read1<uintptr_t>(mesh + offsets::BoneArray + 0x10);
	FTransform bone = mem::Read1<FTransform>(bone_array + (bone_id * 0x60));
	
	
	if (mesh != g_last_component_mesh) {
		g_last_component_mesh = mesh;
		auto probe = mem::Read1<FTransform>(mesh + g_component_offset);
		if (!looks_like_world_transform(probe)) probe_component_offset(mesh);
	}
	FTransform component_to_world = mem::Read1<FTransform>(mesh + g_component_offset);
	D3DMATRIX matrix = matrix_multiplication(bone.to_matrix_with_scale(), component_to_world.to_matrix_with_scale());
	return Vector3(matrix._41, matrix._42, matrix._43);
}






inline bool is_visible_mesh(std::uintptr_t mesh, float tolerance = 0.0f)
{
	if (!mesh || !IsValidAddr(mesh))
		return false;

	const std::uintptr_t ctx = mem::Read1<std::uintptr_t>(mesh + offsets::MeshRenderCtx);
	if (!ctx || !IsValidAddr(ctx))
		return true; // fail open: a stale render offset must not hide every player

	const double world_time = mem::Read1<double>(ctx + offsets::RenderCtxWorldTime);
	const float min_tol = mem::Read1<float>(ctx + offsets::RenderCtxMinTolerance) + 0.000099999997f;
	const float eff_tol = std::fmax(tolerance, min_tol);
	if (!std::isfinite(world_time) || !std::isfinite(eff_tol))
		return true;

	const std::uint8_t flags = mem::Read1<std::uint8_t>(mesh + offsets::RenderFlag);
	const float last_render = (flags & 1u) != 0
		? static_cast<float>(world_time)
		: mem::Read1<float>(mesh + offsets::LastRenderTime);

	return static_cast<double>(eff_tol) >= (world_time - static_cast<double>(last_render));
}
