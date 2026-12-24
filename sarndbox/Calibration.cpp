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

#include "Calibration.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fstream>
#include <stdexcept>
#include <utility>
#include <Math/Math.h>
#include <Math/Interval.h>

bool solveProjection(const std::vector<TiePoint>& tiePoints,int imageWidth,int imageHeight,Math::Matrix& projection,double& residual)
	{
	/* Build the least-squares system for the 3x4 homography mapping camera space
	   to projector image space. Each tie point contributes two equations. */
	Math::Matrix a(12,12,0.0);
	for(std::vector<TiePoint>::const_iterator tpIt=tiePoints.begin();tpIt!=tiePoints.end();++tpIt)
		{
		double eq[2][12];
		eq[0][0]=tpIt->o[0];  eq[0][1]=tpIt->o[1];  eq[0][2]=tpIt->o[2];  eq[0][3]=1.0;
		eq[0][4]=0.0;         eq[0][5]=0.0;         eq[0][6]=0.0;         eq[0][7]=0.0;
		eq[0][8]=-tpIt->p[0]*tpIt->o[0];
		eq[0][9]=-tpIt->p[0]*tpIt->o[1];
		eq[0][10]=-tpIt->p[0]*tpIt->o[2];
		eq[0][11]=-tpIt->p[0];
		
		eq[1][0]=0.0;         eq[1][1]=0.0;         eq[1][2]=0.0;         eq[1][3]=0.0;
		eq[1][4]=tpIt->o[0];  eq[1][5]=tpIt->o[1];  eq[1][6]=tpIt->o[2];  eq[1][7]=1.0;
		eq[1][8]=-tpIt->p[1]*tpIt->o[0];
		eq[1][9]=-tpIt->p[1]*tpIt->o[1];
		eq[1][10]=-tpIt->p[1]*tpIt->o[2];
		eq[1][11]=-tpIt->p[1];
		
		for(int row=0;row<2;++row)
			for(unsigned int i=0;i<12;++i)
				for(unsigned int j=0;j<12;++j)
					a(i,j)+=eq[row][i]*eq[row][j];
		}
	
	/* The solution is the eigenvector belonging to the smallest eigenvalue: */
	std::pair<Math::Matrix,Math::Matrix> qe=a.jacobiIteration();
	unsigned int minEIndex=0;
	double minE=Math::abs(qe.second(0,0));
	for(unsigned int i=1;i<12;++i)
		if(minE>Math::abs(qe.second(i,0)))
			{
			minEIndex=i;
			minE=Math::abs(qe.second(i,0));
			}
	
	Math::Matrix hom(3,4);
	for(int i=0;i<3;++i)
		for(int j=0;j<4;++j)
			hom(i,j)=qe.first(i*4+j,minEIndex);
	
	/* Scale so projected weights are a positive distance from the projector.
	   Mixed signs mean the tie points straddle the projector's plane, which
	   cannot happen for a real capture and indicates a bad set. */
	double wLen=Math::sqrt(Math::sqr(hom(2,0))+Math::sqr(hom(2,1))+Math::sqr(hom(2,2)));
	size_t numNegativeWeights=0;
	for(std::vector<TiePoint>::const_iterator tpIt=tiePoints.begin();tpIt!=tiePoints.end();++tpIt)
		{
		double w=hom(2,3);
		for(int j=0;j<3;++j)
			w+=hom(2,j)*tpIt->o[j];
		if(w<0.0)
			++numNegativeWeights;
		}
	if(numNegativeWeights!=0&&numNegativeWeights!=tiePoints.size())
		return false;
	if(numNegativeWeights>0)
		wLen=-wLen;
	for(int i=0;i<3;++i)
		for(int j=0;j<4;++j)
			hom(i,j)/=wLen;
	
	/* Calculate the residual, and the range of the tie points' depth values
	   -1/w, which is what the 4x4 matrix assembled below maps z to: */
	double res=0.0;
	Math::Interval<double> zRange=Math::Interval<double>::empty;
	for(std::vector<TiePoint>::const_iterator tpIt=tiePoints.begin();tpIt!=tiePoints.end();++tpIt)
		{
		Math::Matrix op(4,1);
		for(int i=0;i<3;++i)
			op(i)=tpIt->o[i];
		op(3)=1.0;
		Math::Matrix pp=hom*op;
		res+=Math::sqr(pp(0)/pp(2)-tpIt->p[0])+Math::sqr(pp(1)/pp(2)-tpIt->p[1]);
		zRange.addValue(-1.0/pp(2));
		}
	residual=Math::sqrt(res/double(tiePoints.size()));
	
	/* Add a margin so surfaces somewhat outside the calibrated volume are still drawn: */
	zRange=Math::Interval<double>(zRange.getMin()*2.0,zRange.getMax()*0.5);
	
	/* Expand the 3x4 homography into a full 4x4 projection: */
	Math::Matrix full(4,4,0.0);
	for(unsigned int j=0;j<4;++j)
		{
		full(0,j)=hom(0,j);
		full(1,j)=hom(1,j);
		full(3,j)=hom(2,j);
		}
	full(2,3)=-1.0;
	
	/* Go from projector pixels to clip coordinates: */
	Math::Matrix invViewport(4,4,1.0);
	invViewport(0,0)=2.0/double(imageWidth);
	invViewport(0,3)=-1.0;
	invViewport(1,1)=2.0/double(imageHeight);
	invViewport(1,3)=-1.0;
	invViewport(2,2)=2.0/(zRange.getSize());
	invViewport(2,3)=-2.0*zRange.getMin()/(zRange.getSize())-1.0;
	projection=invViewport*full;
	
	return true;
	}

void saveProjection(const std::string& fileName,const Math::Matrix& projection)
	{
	/* Write the matrix in the little-endian row-major layout the renderer reads.
	   Not an IO::File, whose destructor terminates the process on a full disk.
	   shortcut: assumes a little-endian host, swap bytes if that ever changes */
	std::ofstream projFile((fileName+".new").c_str(),std::ios::binary);
	for(int i=0;i<4;++i)
		for(int j=0;j<4;++j)
			{
			double value=projection(i,j);
			projFile.write(reinterpret_cast<const char*>(&value),sizeof(value));
			}
	projFile.close();
	if(!projFile)
		throw std::runtime_error(strerror(errno));
	
	replaceFile(fileName);
	}

void replaceFile(const std::string& fileName)
	{
	/* Link instead of renaming, so there is a valid file under the original name
	   at every moment. A failed link only costs the backup: */
	std::string backup=fileName+".bak";
	if(access(fileName.c_str(),F_OK)==0&&(remove(backup.c_str())==0||errno==ENOENT))
		if(link(fileName.c_str(),backup.c_str())!=0)
			perror(("Unable to back up "+fileName).c_str());
	
	if(rename((fileName+".new").c_str(),fileName.c_str())!=0)
		throw std::runtime_error(strerror(errno));
	}
