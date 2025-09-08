#include "Tetrahedron.h"

/**
 *  reference: https://mathworld.wolfram.com/Circumsphere.html
 */
void FTetrahedron::CalculateCircumsphere()
{
	// Matrix composition: each row consists of X, Y, Z coordinates and 1.
	const float a = FMatrix(
		FPlane(A.Position.X, B.Position.X, C.Position.X, D.Position.X),
		FPlane(A.Position.Y, B.Position.Y, C.Position.Y, D.Position.Y),
		FPlane(A.Position.Z, B.Position.Z, C.Position.Z, D.Position.Z),
		FPlane(1.f, 1.f, 1.f, 1.f)
	).Determinant();

	const float APosSqr = A.Position.SizeSquared();
	const float BPosSqr = B.Position.SizeSquared();
	const float CPosSqr = C.Position.SizeSquared();
	const float DPosSqr = D.Position.SizeSquared();

	const float Dx = FMatrix(
		FPlane(APosSqr, BPosSqr, CPosSqr, DPosSqr),
		FPlane(A.Position.Y, B.Position.Y, C.Position.Y, D.Position.Y),
		FPlane(A.Position.Z, B.Position.Z, C.Position.Z, D.Position.Z),
		FPlane(1.f, 1.f, 1.f, 1.f)
	).Determinant();

	const float Dy = -FMatrix(
		FPlane(APosSqr, BPosSqr, CPosSqr, DPosSqr),
		FPlane(A.Position.X, B.Position.X, C.Position.X, D.Position.X),
		FPlane(A.Position.Z, B.Position.Z, C.Position.Z, D.Position.Z),
		FPlane(1.f, 1.f, 1.f, 1.f)
	).Determinant();

	const float Dz = FMatrix(
		FPlane(APosSqr, BPosSqr, CPosSqr, DPosSqr),
		FPlane(A.Position.X, B.Position.X, C.Position.X, D.Position.X),
		FPlane(A.Position.Y, B.Position.Y, C.Position.Y, D.Position.Y),
		FPlane(1.f, 1.f, 1.f, 1.f)
	).Determinant();

	const float c = FMatrix(
		FPlane(APosSqr, BPosSqr, CPosSqr, DPosSqr),
		FPlane(A.Position.X, B.Position.X, C.Position.X, D.Position.X),
		FPlane(A.Position.Y, B.Position.Y, C.Position.Y, D.Position.Y),
		FPlane(A.Position.Z, B.Position.Z, C.Position.Z, D.Position.Z)
	).Determinant();

	Circumcenter        = FVector(Dx / (2 * a), Dy / (2 * a), Dz / (2 * a));
	CircumradiusSquared = ((Dx * Dx) + (Dy * Dy) + (Dz * Dz) - (4 * a * c)) / (4 * a * a);
}
