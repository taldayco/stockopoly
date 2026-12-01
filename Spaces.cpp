#include "Spaces.h"

Spaces::Spaces() { //Since I'd have to manually create a file if I wanted this to be read in from a file,
	//I figured I might as well just input it manually.
	VectorPropertyData temp;

	//GO!
	temp.type = 0;
	temp.spotID = 0;
	temp.cost = 200;
	propertiesInOrder.push_back(temp);

	//Mediterranean avenue
	temp.type = 5;
	temp.cost = 60;
	temp.baseRent = 2;
	temp.rentW1House = 10;
	temp.rentW2House = 30;
	temp.rentW3House = 90;
	temp.rentW4House = 160;
	temp.rentWHotel = 250;
	temp.buildCost = 50;
	temp.color = "brown";
	temp.spotID = 1;
	propertiesInOrder.push_back(temp);

	//Community Chest
	temp.type = 3;
	temp.spotID = 2;
	propertiesInOrder.push_back(temp);

	//Baltic avenue
	temp.type = 5;
	temp.cost = 60;
	temp.baseRent = 4;
	temp.rentW1House = 20;
	temp.rentW2House = 60;
	temp.rentW3House = 180;
	temp.rentW4House = 320;
	temp.rentWHotel = 450;
	temp.buildCost = 50;
	temp.color = "brown";
	temp.spotID = 3;
	propertiesInOrder.push_back(temp);

	//Income Tax
	temp.type = 1;
	temp.cost = 200;
	temp.spotID = 4;
	propertiesInOrder.push_back(temp);

	//Reading Railroad
	temp.type = 7;
	temp.cost = 200;
	temp.baseRent = 25;
	temp.spotID = 5;
	propertiesInOrder.push_back(temp);

	//Chance
	temp.type = 2;
	temp.spotID = 36;
	propertiesInOrder.push_back(temp);

	//Park place
	temp.type = 5;
	temp.cost = 350;
	temp.baseRent = 35;
	temp.rentW1House = 175;
	temp.rentW2House = 500;
	temp.rentW3House = 1100;
	temp.rentW4House = 1300;
	temp.rentWHotel = 1500;
	temp.buildCost = 200;
	temp.color = "blue";
	temp.spotID = 37;
	propertiesInOrder.push_back(temp);

	//Luxury Tax
	temp.type = 1;
	temp.cost = 100;
	temp.spotID = 38;
	propertiesInOrder.push_back(temp);

	//Boardwalk
	temp.type = 5; 
	temp.cost = 400;
	temp.baseRent = 50;
	temp.rentW1House = 200;
	temp.rentW2House = 600;
	temp.rentW3House = 1400;
	temp.rentW4House = 1700;
	temp.rentWHotel = 2000;
	temp.buildCost = 20;
	temp.color = "blue";
	temp.spotID = 39;
	propertiesInOrder.push_back(temp);


}
