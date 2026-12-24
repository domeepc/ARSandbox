/***********************************************************************
TestCalibration - Checks the projector calibration solver and file writer
against a made-up projector. Run with "make TestCalibration &&
bin/TestCalibration".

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

#undef NDEBUG
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <iostream>

#include "Calibration.h"

int main(void)
	{
	/* A projector 20cm beside and slightly tilted against a camera looking along -z: */
	const int imageSize[2]={1024,768};
	const double hom[3][4]={{1000.0,10.0,-512.0,-20000.0},{5.0,-1100.0,-384.0,3000.0},{0.05,0.02,-1.0,10.0}};
	
	std::vector<TiePoint> tiePoints;
	for(int i=0;i<12;++i)
		{
		TiePoint tp;
		tp.o[0]=(i%4)*25.0-37.5;
		tp.o[1]=(i/4)*30.0-30.0;
		tp.o[2]=-100.0+((i*5)%12)*2.0;
		double h[3];
		for(int j=0;j<3;++j)
			h[j]=hom[j][0]*tp.o[0]+hom[j][1]*tp.o[1]+hom[j][2]*tp.o[2]+hom[j][3];
		tp.p[0]=h[0]/h[2];
		tp.p[1]=h[1]/h[2];
		tiePoints.push_back(tp);
		}
	
	Math::Matrix projection(4,4);
	double residual=-1.0;
	assert(solveProjection(tiePoints,imageSize[0],imageSize[1],projection,residual));
	assert(residual>=0.0&&residual<0.01);
	
	/* Every tie point must land on its own pixel, in front of the projector and inside the depth range: */
	for(std::vector<TiePoint>::iterator tpIt=tiePoints.begin();tpIt!=tiePoints.end();++tpIt)
		{
		double c[4];
		for(int i=0;i<4;++i)
			c[i]=projection(i,0)*tpIt->o[0]+projection(i,1)*tpIt->o[1]+projection(i,2)*tpIt->o[2]+projection(i,3);
		assert(c[3]>0.0);
		assert(fabs((c[0]/c[3]+1.0)*0.5*imageSize[0]-tpIt->p[0])<0.05);
		assert(fabs((c[1]/c[3]+1.0)*0.5*imageSize[1]-tpIt->p[1])<0.05);
		assert(fabs(c[2]/c[3])<1.0);
		}
	
	/* A point mirrored through the projector's center projects to the same pixel from behind: */
	std::vector<TiePoint> bad=tiePoints;
	double center[3];
	{
	/* Solve hom*(center,1)=0 by Cramer's rule: */
	double d[4];
	for(int c=0;c<4;++c)
		{
		double m[3][3];
		for(int i=0;i<3;++i)
			for(int j=0;j<3;++j)
				m[i][j]=c==j+1?-hom[i][3]:hom[i][j];
		d[c]=m[0][0]*(m[1][1]*m[2][2]-m[1][2]*m[2][1])-m[0][1]*(m[1][0]*m[2][2]-m[1][2]*m[2][0])+m[0][2]*(m[1][0]*m[2][1]-m[1][1]*m[2][0]);
		}
	for(int i=0;i<3;++i)
		center[i]=d[i+1]/d[0];
	}
	for(int i=0;i<3;++i)
		bad[0].o[i]=2.0*center[i]-bad[0].o[i];
	assert(!solveProjection(bad,imageSize[0],imageSize[1],projection,residual));
	
	/* Saving twice must leave the new matrix, a backup, and no temporary file: */
	char dir[]="/tmp/TestCalibrationXXXXXX";
	assert(mkdtemp(dir)!=0);
	std::string fileName=std::string(dir)+"/ProjectorMatrix.dat";
	saveProjection(fileName,projection);
	saveProjection(fileName,projection);
	FILE* file=fopen(fileName.c_str(),"rb");
	assert(file!=0);
	double saved[17];
	assert(fread(saved,sizeof(double),17,file)==16);
	fclose(file);
	assert(saved[1]==projection(0,1)&&saved[15]==projection(3,3));
	assert(remove((fileName+".new").c_str())!=0);
	assert(remove((fileName+".bak").c_str())==0);
	assert(remove(fileName.c_str())==0);
	assert(remove(dir)==0);
	
	std::cout<<"Calibration test passed"<<std::endl;
	return 0;
	}
