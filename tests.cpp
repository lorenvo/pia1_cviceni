#include "Polygon.h"
#include "Point.h"

static int failures = 0; 

#define CHECK( condition )  
    do
    {
            if( !(condition)){

            }
    } 
    



//definice jednotlivych testu
void 
testAreaAndContains()
{
    const Rectangle rectangle( 0, 0, 2, 3 );
    CHECK_CLOSE( rectangle.area(), 6); // 6
    CHECK( rectangle.contains( 1, 1) ); // true
    CHECK( !rectangle.contains( 3, 1) ); // false

    const Triangle triangle( {0, 0}, {4, 0}, {0, 3} );
    CHECK_CLOSE( triangle.area(), 6);

    const Triangle triangle( {0, 0}, {0, 3}, {0, 4});
    CHECK_CLOSE( triangle,area(), 6);

}


void 
testConvexity()
{
    std::vector< Point > square( {0, 0}, {0, 2}, {2, 2}, {2, 0} );
    std::vector< Point > arrow ( {0, 0}, {2, 1}, {0, 2}, {1, 1} );

    CHECK( isConvex ( square ) );
    CHECK( !isConvex ( arrow ) );
}

void 
testInvalidPolygons()
{
    //zkusime vytvorit neplatny n-uhelnik a ocekavame, ze se nevytvori
    Polygon( {0, 0}, {1, 1} )  // false
    Polygon( {0, 0}, {1, 1}, {2, 2} ) // false
    Polygon( {0, 0}, {2, 1}, {0, 2}, {1, 1} ) //false


}

int main()
{
    //volani jednotlivich testu 

}