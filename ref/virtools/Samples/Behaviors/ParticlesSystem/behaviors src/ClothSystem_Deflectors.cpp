
#include "CKAll.h"

#include "ClothSystem.h"

void				
ClothSystem::_SatisfySphereDeflectors(const XObjectPointerArray& iSpheres)
{
	for (CKObject** it = iSpheres.Begin(); it != iSpheres.End(); ++it) {
		
		CK3dEntity* ent = (CK3dEntity*)*it;
		if (!ent->IsActiveInCurrentScene()) continue;
		
		// AABB fast rejection
		const VxBbox& clothBox	= m_Referential->GetBoundingBox();
		const VxBbox& worldbox	= ent->GetBoundingBox();
		if(!VxIntersect::AABBAABB(worldbox,clothBox)) continue;
		
		VxVector center,delta;
		m_Referential->InverseTransform(&center,&ent->GetWorldMatrix()[3]);

		float radius			= ent->GetRadius();
		float sphereInverseMass	= 1.0f;
		bool sphereIsFree		= false;

		Node* n = m_Nodes;
		int vcount = m_Width * m_Height;
		for (int i=0; i<vcount; ++i, ++n) {

			delta = n->position - center;
			float difference = radius - delta.Magnitude();

			if (difference > 0.0f) { // we have a collision project objects to resolve collision
				float massFactor = m_PointInverseMass + sphereInverseMass;
				delta.Normalize();
			
				// behavior depends on which object is free to move
				int freeValue = (n->hook ? 0 : 1) + (sphereIsFree ? 2 : 0);

				switch(freeValue)
				{
				case 0: // neither is free
					break;
					
				case 1: // only point is free
					delta *= difference;
					n->position += delta;
					break;
					
				case 2: // only sphere is free
					delta *= -difference;
					center += delta;
					break;
					
				case 3: // both are free
					{
						VxVector pointDelta, sphereDelta;
						// move point
						pointDelta = delta * (difference*m_PointInverseMass/massFactor);
						n->position += pointDelta;
						
						// move sphere
						sphereDelta = delta * ((-difference)*sphereInverseMass/massFactor);
						center += sphereDelta;
					}
					break;
				}

				
			}

		}

		// Update the sphere
		ent->SetPosition(&center,m_Referential);
		
	}

}

void				
ClothSystem::_SatisfyInfinitePlaneDeflectors(const XObjectPointerArray& iPlanes)
{
	for (CKObject** it = iPlanes.Begin(); it != iPlanes.End(); ++it) {
		
		CK3dEntity* ent = (CK3dEntity*)*it;
		if (!ent->IsActiveInCurrentScene()) continue;
		
		VxVector center,normal;
		m_Referential->InverseTransform(&center,&ent->GetWorldMatrix()[3]);
		m_Referential->InverseTransformVector(&normal,&ent->GetWorldMatrix()[1]);

		VxPlane plane;
		plane.Create(Normalize(normal), center);

		// AABB / Plane fast rejection
		if (plane.Classify(m_Referential->GetBoundingBox(TRUE),m_Referential->GetWorldMatrix()) > 0.0f) 
			continue;
	

		int vcount = m_Width * m_Height;
		Node* n = m_Nodes;
		for (int i=0; i<vcount; ++i, ++n) {

			float d;
			if (!n->hook && (d = plane.Classify(n->position)) < 0.0f) { // the point is under the plane
				n->position -= d*plane.m_Normal;
			}

		}
	}
}

void				
ClothSystem::_SatisfyBoxDeflectors(const XObjectPointerArray& iMeshes)
{
	CKRenderManager* rm = m_Referential->GetCKContext()->GetRenderManager();

	for (CKObject** it = iMeshes.Begin(); it != iMeshes.End(); ++it) {
		
		CK3dEntity* ent = (CK3dEntity*)*it;
		if (!ent->IsActiveInCurrentScene()) continue;

		// AABB fast rejection
		const VxBbox& clothBox	= m_Referential->GetBoundingBox();
		const VxBbox& worldbox	= ent->GetBoundingBox();
		if (!VxIntersect::AABBAABB(worldbox,clothBox)) continue;

		CKMesh* mesh = ent->GetCurrentMesh();

		VxIntersectionDesc desc;

		const VxMatrix& invMatrix	= ent->GetInverseWorldMatrix();
		const VxMatrix& worldMatrix = m_Referential->GetWorldMatrix();

		VxMatrix transfo = invMatrix * worldMatrix;
		VxMatrix invTransfo;
		Vx3DInverseMatrix(invTransfo,transfo);

		VxBbox localBox = ent->GetBoundingBox(TRUE);
		VxVector center = localBox.GetCenter();

		VxVector temp;

		int vcount = m_Width * m_Height;
		Node* n = m_Nodes;
		for (int i=0; i<vcount; ++i, ++n) {

			Vx3DMultiplyMatrixVector(&temp, transfo, &n->position);
			
			if (localBox.VectorIn(temp)) { // the point is inside, need replacement

				for (int axis = 0; axis < 3; ++axis) {
					if (temp.v[axis] > center.v[axis]) { // test to the max
						
						if ((XAbs(temp.v[(axis+1)%3] - center.v[(axis+1)%3]) < XAbs(temp.v[axis] - center.v[axis])) &&
							(XAbs(temp.v[(axis+2)%3] - center.v[(axis+2)%3]) < XAbs(temp.v[axis] - center.v[axis]))) { // Good octent
							temp.v[axis] = localBox.Max.v[axis];
						}

					} else { // test to the min

						if ((XAbs(temp.v[(axis+1)%3] - center.v[(axis+1)%3]) < XAbs(temp.v[axis] - center.v[axis])) &&
							(XAbs(temp.v[(axis+2)%3] - center.v[(axis+2)%3]) < XAbs(temp.v[axis] - center.v[axis]))) { // Good octent
							temp.v[axis] = localBox.Min.v[axis];
						}
					}
				}
				
				// rm->RegisterPoint(temp,0xffffffff,100,&ent->GetWorldMatrix());
				
				Vx3DMultiplyMatrixVector(&n->position, invTransfo, &temp);
			}
		}
	}
}

void				
ClothSystem::_SatisfyMeshDeflectors(const XObjectPointerArray& iMeshes)
{
	CKRenderManager* rm = m_Referential->GetCKContext()->GetRenderManager();

	for (CKObject** it = iMeshes.Begin(); it != iMeshes.End(); ++it) {
		
		CK3dEntity* ent = (CK3dEntity*)*it;
		if (!ent->IsActiveInCurrentScene()) continue;

		// AABB fast rejection
		const VxBbox& clothBox	= m_Referential->GetBoundingBox();
		const VxBbox& worldbox	= ent->GetBoundingBox();
		if (!VxIntersect::AABBAABB(worldbox,clothBox)) continue;

		CKMesh* mesh = ent->GetCurrentMesh();

		VxIntersectionDesc desc;

		int vcount = m_Width * m_Height;
		Node* n = m_Nodes;
		for (int i=0; i<vcount; ++i, ++n) {

			if (ent->RayIntersection(&n->oldPosition,&n->position,&desc,m_Referential,CKRAYINTERSECTION_SEGMENT/*,CK_RAYINTERSECTION(CKRAYINTERSECTION_FIRSTCONTACT|CKRAYINTERSECTION_SEGMENT)*/)) {
				// Contact
				m_Referential->InverseTransform(&n->position,&desc.IntersectionPoint,ent);

				///rm->RegisterPoint((VxVector&)n->position,0xffffffff,1000,&m_Referential->GetWorldMatrix());
			}

		}


	}
}
