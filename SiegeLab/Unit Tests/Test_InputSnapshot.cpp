#include "pch.h"

#include "InputController.h"

namespace tests
{
  TEST(InputSnapshotTests, IN01_LevelSelectionFieldsDefaultToFalse)
  {
    const siegelablib::InputSnapshot snapshot;
    EXPECT_FALSE(snapshot.loadF1);
    EXPECT_FALSE(snapshot.loadF2);
    EXPECT_FALSE(snapshot.loadF3);
  }

  TEST(InputSnapshotTests, IN02_LevelSelectionFieldsCanRepresentEachLevel)
  {
    siegelablib::InputSnapshot snapshot;
    snapshot.loadF1 = true;
    EXPECT_TRUE(snapshot.loadF1);
    EXPECT_FALSE(snapshot.loadF2);
    EXPECT_FALSE(snapshot.loadF3);

    snapshot.loadF1 = false;
    snapshot.loadF2 = true;
    EXPECT_FALSE(snapshot.loadF1);
    EXPECT_TRUE(snapshot.loadF2);
    EXPECT_FALSE(snapshot.loadF3);

    snapshot.loadF2 = false;
    snapshot.loadF3 = true;
    EXPECT_FALSE(snapshot.loadF1);
    EXPECT_FALSE(snapshot.loadF2);
    EXPECT_TRUE(snapshot.loadF3);
  }
}
