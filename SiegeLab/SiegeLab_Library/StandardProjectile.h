#ifndef SIEGELAB_LIBRARY_STANDARDPROJECTILE_H_
#define SIEGELAB_LIBRARY_STANDARDPROJECTILE_H_
#include "Projectile.h"

namespace siegelablib 
{

    class StandardProjectile : public Projectile 
    {
    public:
        StandardProjectile();
        void draw() override;

    protected:
        void configurePhysics() override;
    };

}
#endif