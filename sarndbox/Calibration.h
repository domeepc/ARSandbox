/***********************************************************************
Calibration - Projector calibration solver and calibration file writers
shared by the sandbox and the stand-alone CalibrateProjector utility.

This file is part of the Augmented Reality Sandbox (SARndbox).

The Augmented Reality Sandbox is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the
License, or (at your option) any later version.

The Augmented Reality Sandbox is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
General Public License for more details.

You should have received a copy of the GNU General Public License along
with the Augmented Reality Sandbox; if not, write to the Free Software
Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
***********************************************************************/

#ifndef CALIBRATION_INCLUDED
#define CALIBRATION_INCLUDED

#include <string>
#include <vector>
#include <Math/Matrix.h>
#include <Geometry/Point.h>

struct TiePoint // A correspondence between projector image and camera space
	{
	/* Elements: */
	public:
	Geometry::Point<double,2> p; // Position in projector image space
	Geometry::Point<double,3> o; // Position in 3D camera space
	};

bool solveProjection(const std::vector<TiePoint>& tiePoints,int imageWidth,int imageHeight,Math::Matrix& projection,double& residual); // Calculates the 4x4 projection from camera space to clip space and its RMS residual in projector pixels; returns false and leaves results unchanged if tie points end up on both sides of the projector's plane
void saveProjection(const std::string& fileName,const Math::Matrix& projection); // Writes a 4x4 projection matrix in the format read by the sandbox; throws exception and keeps the existing file on error
void replaceFile(const std::string& fileName); // Atomically replaces the given file with the complete new version in "<fileName>.new", keeping the old one as "<fileName>.bak"; throws exception on error

#endif
