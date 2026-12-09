#include "Spaces.h"

Spaces::Spaces() { //Since I'd have to manually create a file if I wanted this to be read in from a file,
	//I figured I might as well just input it manually.
	propertyData temp;

	//GO!
	temp.type = 0;
	temp.spotID = 0;
	temp.cost = 200;
	propertiesInOrder.push_back(temp);

	//Mediterranean avenue
	temp.name = "Mediterranean Avenue";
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
	temp.name = "Baltic Avenue";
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
	temp.name = "Reading Railroad";
	temp.type = 7;
	temp.cost = 200;
	temp.baseRent = 25;
	temp.spotID = 5;
	temp.color = "railroad";
	propertiesInOrder.push_back(temp);

	//Oriental Avenue
	temp.name = "Oriental Avenue";
	temp.type = 5;
	temp.cost = 100;
	temp.baseRent = 6;
	temp.rentW1House = 30;
	temp.rentW2House = 90;
	temp.rentW3House = 270;
	temp.rentW4House = 400;
	temp.rentWHotel = 550;
	temp.buildCost = 50;
	temp.color = "teal";
	temp.spotID = 6;
	propertiesInOrder.push_back(temp);

	//Chance
	temp.type = 2;
	temp.spotID = 7;
	propertiesInOrder.push_back(temp);

	//Vermont Avenue
	temp.name = "Vermont Avenue";
	temp.type = 5;
	temp.cost = 100;
	temp.baseRent = 6;
	temp.rentW1House = 30;
	temp.rentW2House = 90;
	temp.rentW3House = 270;
	temp.rentW4House = 400;
	temp.rentWHotel = 550;
	temp.buildCost = 50;
	temp.color = "teal";
	temp.spotID = 8;
	propertiesInOrder.push_back(temp);

	//Connecticut Avenue
	temp.name = "Connecticut Avenue";
	temp.type = 5;
	temp.cost = 120;
	temp.baseRent = 8;
	temp.rentW1House = 40;
	temp.rentW2House = 100;
	temp.rentW3House = 300;
	temp.rentW4House = 450;
	temp.rentWHotel = 600;
	temp.buildCost = 60;
	temp.color = "teal";
	temp.spotID = 9;
	propertiesInOrder.push_back(temp);

	//Jail/Just Visiting
	temp.type = 4;
	temp.spotID = 10;
	propertiesInOrder.push_back(temp);

	//St. Charles Place
	temp.name = "St. Charles Place";
	temp.type = 5;
	temp.cost = 140;
	temp.baseRent = 10;
	temp.rentW1House = 50;
	temp.rentW2House = 150;
	temp.rentW3House = 450;
	temp.rentW4House = 625;
	temp.rentWHotel = 750;
	temp.buildCost = 100;
	temp.color = "pink";
	temp.spotID = 11;
	propertiesInOrder.push_back(temp);

	//Electric Company
	temp.name = "Electric Company";
	temp.type = 6;
	temp.cost = 150;
	temp.spotID = 12;
	temp.color = "utility";
	propertiesInOrder.push_back(temp);

	//States Avenue
	temp.name = "States Avenue";
	temp.type = 5;
	temp.cost = 140;
	temp.baseRent = 10;
	temp.rentW1House = 50;
	temp.rentW2House = 150;
	temp.rentW3House = 450;
	temp.rentW4House = 625;
	temp.rentWHotel = 750;
	temp.buildCost = 100;
	temp.color = "pink";
	temp.spotID = 13;
	propertiesInOrder.push_back(temp);

	//Virginia Avenue
	temp.name = "Virginia Avenue";
	temp.type = 5;
	temp.cost = 160;
	temp.baseRent = 12;
	temp.rentW1House = 60;
	temp.rentW2House = 180;
	temp.rentW3House = 500;
	temp.rentW4House = 700;
	temp.rentWHotel = 900;
	temp.buildCost = 100;
	temp.color = "pink";
	temp.spotID = 14;
	propertiesInOrder.push_back(temp);

	//Pennsylvania Railroad
	temp.name = "Pennsylvania Railroad";
	temp.type = 7;
	temp.cost = 200;
	temp.baseRent = 25;
	temp.spotID = 15;
	temp.color = "railroad";
	propertiesInOrder.push_back(temp);

	//St. James Place
	temp.name = "St. James Place";
	temp.type = 5;
	temp.cost = 180;
	temp.baseRent = 14;
	temp.rentW1House = 70;
	temp.rentW2House = 200;
	temp.rentW3House = 550;
	temp.rentW4House = 750;
	temp.rentWHotel = 950;
	temp.buildCost = 100;
	temp.color = "orange";
	temp.spotID = 16;
	propertiesInOrder.push_back(temp);

	//Community Chest
	temp.type = 3;
	temp.spotID = 17;
	propertiesInOrder.push_back(temp);

	//Tennessee Avenue
	temp.name = "Tennessee Avenue";
	temp.type = 5;
	temp.cost = 180;
	temp.baseRent = 14;
	temp.rentW1House = 70;
	temp.rentW2House = 200;
	temp.rentW3House = 550;
	temp.rentW4House = 750;
	temp.rentWHotel = 950;
	temp.buildCost = 100;
	temp.color = "orange";
	temp.spotID = 18;
	propertiesInOrder.push_back(temp);

	//New York Avenue
	temp.name = "New York Avenue";
	temp.type = 5;
	temp.cost = 200;
	temp.baseRent = 16;
	temp.rentW1House = 80;
	temp.rentW2House = 220;
	temp.rentW3House = 600;
	temp.rentW4House = 800;
	temp.rentWHotel = 1000;
	temp.buildCost = 100;
	temp.color = "orange";
	temp.spotID = 19;
	propertiesInOrder.push_back(temp);

	//Free Parking
	temp.type = -1; //No type, as free parking does nothign
	temp.spotID = 20;
	propertiesInOrder.push_back(temp);

	//Kentucky Avenue
	temp.name = "Kentucky Avenue";
	temp.type = 5;
	temp.cost = 220;
	temp.baseRent = 18;
	temp.rentW1House = 90;
	temp.rentW2House = 150;
	temp.rentW3House = 700;
	temp.rentW4House = 875;
	temp.rentWHotel = 1050;
	temp.buildCost = 150;
	temp.color = "red";
	temp.spotID = 21;
	propertiesInOrder.push_back(temp);

	//Chance
	temp.type = 2;
	temp.spotID = 22;
	propertiesInOrder.push_back(temp);

	//Indiana Avenue
	temp.name = "Indiana Avenue";
	temp.type = 5;
	temp.cost = 220;
	temp.baseRent = 18;
	temp.rentW1House = 90;
	temp.rentW2House = 250;
	temp.rentW3House = 700;
	temp.rentW4House = 875;
	temp.rentWHotel = 1050;
	temp.buildCost = 150;
	temp.color = "red";
	temp.spotID = 23;
	propertiesInOrder.push_back(temp);

	//Illinois Avenue
	temp.name = "Illinois Avenue";
	temp.type = 5;
	temp.cost = 240;
	temp.baseRent = 20;
	temp.rentW1House = 100;
	temp.rentW2House = 300;
	temp.rentW3House = 750;
	temp.rentW4House = 925;
	temp.rentWHotel = 1100;
	temp.buildCost = 150;
	temp.color = "red";
	temp.spotID = 24;
	propertiesInOrder.push_back(temp);

	//B. & O. Railroad
	temp.name = "B. & O. Railroad";
	temp.type = 7;
	temp.cost = 200;
	temp.baseRent = 25;
	temp.spotID = 25;
	temp.color = "railroad";
	propertiesInOrder.push_back(temp);

	//Atlantic Avenue
	temp.name = "Atlantic Avenue";
	temp.type = 5;
	temp.cost = 260;
	temp.baseRent = 22;
	temp.rentW1House = 110;
	temp.rentW2House = 330;
	temp.rentW3House = 800;
	temp.rentW4House = 975;
	temp.rentWHotel = 1150;
	temp.buildCost = 150;
	temp.color = "yellow";
	temp.spotID = 26;
	propertiesInOrder.push_back(temp);

	//Ventnor Avenue
	temp.name = "Ventnor Avenue";
	temp.type = 5;
	temp.cost = 260;
	temp.baseRent = 22;
	temp.rentW1House = 110;
	temp.rentW2House = 330;
	temp.rentW3House = 800;
	temp.rentW4House = 975;
	temp.rentWHotel = 1150;
	temp.buildCost = 150;
	temp.color = "yellow";
	temp.spotID = 27;
	propertiesInOrder.push_back(temp);

	//Water Works
	temp.type = 6;
	temp.cost = 150;
	temp.spotID = 28;
	temp.color = "utility";
	temp.name = "Water Works";
	propertiesInOrder.push_back(temp);

	//Marvin Gardens
	temp.type = 5;
	temp.cost = 280;
	temp.baseRent = 24;
	temp.rentW1House = 120;
	temp.rentW2House = 360;
	temp.rentW3House = 850;
	temp.rentW4House = 1025;
	temp.rentWHotel = 1200;
	temp.buildCost = 150;
	temp.color = "yellow";
	temp.name = "Marvin Gardens";
	temp.spotID = 29;
	propertiesInOrder.push_back(temp);

	//Go to Jail
	temp.type = 8;
	temp.spotID = 30;
	propertiesInOrder.push_back(temp);

	//Pacific Avenue
	temp.type = 5;
	temp.cost = 300;
	temp.baseRent = 26;
	temp.rentW1House = 130;
	temp.rentW2House = 390;
	temp.rentW3House = 900;
	temp.rentW4House = 1100;
	temp.rentWHotel = 1275;
	temp.buildCost = 200;
	temp.color = "green";
	temp.name = "Pacific Avenue";
	temp.spotID = 31;
	propertiesInOrder.push_back(temp);

	//North Carolina Avenue
	temp.name = "North Carolina Avenue";
	temp.type = 5;
	temp.cost = 300;
	temp.baseRent = 26;
	temp.rentW1House = 130;
	temp.rentW2House = 390;
	temp.rentW3House = 900;
	temp.rentW4House = 1100;
	temp.rentWHotel = 1275;
	temp.buildCost = 200;
	temp.color = "green";
	temp.spotID = 32;
	propertiesInOrder.push_back(temp);

	//Community Chest
	temp.type = 3;
	temp.spotID = 33;
	propertiesInOrder.push_back(temp);

	//Pennsylvania Avenue
	temp.name = "Pennsylvania Avenue";
	temp.type = 5;
	temp.cost = 320;
	temp.baseRent = 28;
	temp.rentW1House = 150;
	temp.rentW2House = 450;
	temp.rentW3House = 1000;
	temp.rentW4House = 1200;
	temp.rentWHotel = 1400;
	temp.buildCost = 200;
	temp.color = "green";
	temp.spotID = 34;
	propertiesInOrder.push_back(temp);

	//Short Railroad
	temp.name = "Short Railroad";
	temp.type = 7;
	temp.cost = 200;
	temp.baseRent = 25;
	temp.spotID = 35;
	temp.color = "railroad";
	propertiesInOrder.push_back(temp);

	//Chance
	temp.type = 2;
	temp.spotID = 36;
	propertiesInOrder.push_back(temp);

	//Park place
	temp.name = "Park Place";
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
	temp.name = "Boardwalk";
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
