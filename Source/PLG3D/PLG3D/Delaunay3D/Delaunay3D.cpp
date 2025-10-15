#include "Delaunay3D.h"


Delaunay3D Delaunay3D::Tetrahedralize(const TArray<FVertex>& InVertices)
{
	Delaunay3D Delaunay = Delaunay3D();
	Delaunay.Vertices   = InVertices;
	Delaunay.PerformTetrahedralization();
	return Delaunay;
}

void Delaunay3D::PerformTetrahedralization()
{
	if (Vertices.Num() == 0) return;

	// Calculate bounding box.
	float MinX = Vertices[0].Position.X;
	float MinY = Vertices[0].Position.Y;
	float MinZ = Vertices[0].Position.Z;
	float MaxX = MinX;
	float MaxY = MinY;
	float MaxZ = MinZ;

	for (const FVertex Vertex : Vertices)
	{
		MinX = FMath::Min(MinX, Vertex.Position.X);
		MinY = FMath::Min(MinY, Vertex.Position.Y);
		MinZ = FMath::Min(MinZ, Vertex.Position.Z);
		MaxX = FMath::Max(MaxX, Vertex.Position.X);
		MaxY = FMath::Max(MaxY, Vertex.Position.Y);
		MaxZ = FMath::Max(MaxZ, Vertex.Position.Z);
	}

	float Dx       = MaxX - MinX;
	float Dy       = MaxY - MinY;
	float Dz       = MaxZ - MinZ;
	float DeltaMax = FMath::Max3(Dx, Dy, Dz) * 2.0f;

	// Create super tetrahedron.
	FVertex P1(FVector(MinX - 1.f, MinY - 1.f, MinZ - 1.f));
	FVertex P2(FVector(MaxX + DeltaMax, MinY - 1.f, MinZ - 1.f));
	FVertex P3(FVector(MinX - 1.f, MaxY + DeltaMax, MinZ - 1.f));
	FVertex P4(FVector(MinX - 1.f, MinY - 1.f, MaxZ + DeltaMax));

	Tetrahedrons.Add(FTetrahedron(P1, P2, P3, P4));

	// Perform triangulation for each vertex.
	for (const FVertex& Vertex : Vertices)
	{
		TArray<FTriangle> TriangleBuffer;

		// Find tetrahedron whose circumsphere contains the vertex.
		for (FTetrahedron& Tet : Tetrahedrons)
		{
			if (Tet.CircumsphereContains(Vertex.Position))
			{
				Tet.IsBad = true;
				TriangleBuffer.Add(FTriangle(Tet.A, Tet.B, Tet.C));
				TriangleBuffer.Add(FTriangle(Tet.A, Tet.B, Tet.D));
				TriangleBuffer.Add(FTriangle(Tet.A, Tet.C, Tet.D));
				TriangleBuffer.Add(FTriangle(Tet.B, Tet.C, Tet.D));
			}
		}

		// Remove 'bad' tetrahedrons and triangles.
		Tetrahedrons.RemoveAll([](const FTetrahedron& Tet) { return Tet.IsBad; });

		TMap<FTriangle, int32> TriangleCounts;
		for (const FTriangle& Tri : TriangleBuffer)
		{
			TriangleCounts.FindOrAdd(Tri, 0)++;
		}

		TriangleBuffer.Reset();
		for (const auto& [Tri, Cnt] : TriangleCounts)
		{
			if (Cnt == 1) TriangleBuffer.Add(Tri);
		}

		// Create new tetrahedron from the remaining triangles.
		for (const FTriangle& Tri : TriangleBuffer)
		{
			Tetrahedrons.Add(FTetrahedron(Tri.U, Tri.V, Tri.W, Vertex));
		}
	}

	// Remove tetrahedrons that include vertices from the super tetrahedron.
	Tetrahedrons.RemoveAll([P1, P2, P3, P4](const FTetrahedron& Tet)
	{
		return Tet.ContainsVertex(P1) || Tet.ContainsVertex(P2) ||
		       Tet.ContainsVertex(P3) || Tet.ContainsVertex(P4);
	});

	TSet<FDelaunayEdge> EdgeSet;
	EdgeSet.Reserve(Tetrahedrons.Num() * 6);
	for (const FTetrahedron& Tet : Tetrahedrons)
	{
		EdgeSet.Add(FDelaunayEdge(Tet.A, Tet.B));
		EdgeSet.Add(FDelaunayEdge(Tet.B, Tet.C));
		EdgeSet.Add(FDelaunayEdge(Tet.C, Tet.A));
		EdgeSet.Add(FDelaunayEdge(Tet.D, Tet.A));
		EdgeSet.Add(FDelaunayEdge(Tet.D, Tet.B));
		EdgeSet.Add(FDelaunayEdge(Tet.D, Tet.C));
	}

	Edges.Reset();
	Edges.Append(EdgeSet.Array());

	EnsureAllVerticesConnected();
}

void Delaunay3D::EnsureAllVerticesConnected()
{
	// Check if each input vertex is included in the final triangulation.
	TSet<FVertex> IncludedVertices;
	for (const FTetrahedron& Tet : Tetrahedrons)
	{
		IncludedVertices.Add(Tet.A);
		IncludedVertices.Add(Tet.B);
		IncludedVertices.Add(Tet.C);
		IncludedVertices.Add(Tet.D);
	}

	// Process disconnected vertices.
	for (const FVertex& Vertex : Vertices)
	{
		if (!IncludedVertices.Contains(Vertex))
		{
			ConnectOrphanVertex(Vertex);
		}
	}
}

void Delaunay3D::ConnectOrphanVertex(const FVertex& Vertex)
{
	float   MinDistSq = MAX_flt;
	FVertex NearestVertex;
	bool    bFoundNearestVertex = false;

	for (const FTetrahedron& Tet : Tetrahedrons)
	{
		const FVertex TetVertices[] = {Tet.A, Tet.B, Tet.C, Tet.D};
		for (const FVertex& TetVertex : TetVertices)
		{
			float DistSq = FVector::DistSquared(Vertex.Position, TetVertex.Position);
			if (DistSq < MinDistSq)
			{
				MinDistSq           = DistSq;
				NearestVertex       = TetVertex;
				bFoundNearestVertex = true;
			}
		}
	}

	if (bFoundNearestVertex)
	{
		Edges.Add(FDelaunayEdge(Vertex, NearestVertex));
	}
}
