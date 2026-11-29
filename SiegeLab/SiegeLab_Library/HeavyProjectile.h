#ifndef SIEGELAB_LIBRARY_HEAVYPROJECTILE_H_
#define SIEGELAB_LIBRARY_HEAVYPROJECTILE_H_ 
#include "Projectile.h"

namespace siegelablib 
{

    class HeavyProjectile : public Projectile 
    {
    public:
        HeavyProjectile();
        void draw() override;
        float getRadius() const override;

    protected:
        void configurePhysics() override;
    };

}
#endif