#include "assembly/composed_snode.h"
#include "composed_projection_fixture.h"
#include <algorithm>
#include <cstdio>

int main() {
  using composed_fixture::check;
  using namespace assembly;
  auto actor=warm::new_uuid();
  auto pin=composed_fixture::separated(warm::new_uuid(),actor,warm::new_uuid());
  pin.focal_fields.clear();
  auto source=ActiveAssembly::assemble(std::move(pin),actor,false);
  engine::InstanceSettings settings;
  settings.cpu_threads=2;
  // Fixed focus on one of two siblings. The study root is elsewhere.
  warm::OccurrenceId root{7,{}},focus{7,{0}},other{7,{1}};
  ComposedPose poses{{root,{0,0,0}},{focus,{1,0,0}},{other,{2,0,0}}};
  ComposedSNode owner(settings,actor,source,&poses,focus);
  auto initial=owner.observe();
  check(initial.visits.size()==3 && owner.identity(initial.focus)==focus,"wrong focus");
  check(initial.units==2 && initial.pitch==0.0625,"wrong focus scale");
  check(initial.visits[1].cell==32*4096+32*64+32,"focus is not at local zero");
  check(initial.visits[0].cell==initial.visits[1].cell-8*4096,"negative local coordinate");

  // The optional runtime trace groups actual mask writes by these frames.
  auto report=[](const char *name,const ComposedFrame &frame){
    std::printf("frame %s",name);
    for (auto &v:frame.visits) std::printf(" %d",v.cell);
    std::puts("");
  };
  report("initial",initial);
  poses.at(other)[0]=2.0625f;
  owner.select(source,&poses);
  auto same=owner.observe();
  check(same.visits.size()==3 && same.visits[2].cell==initial.visits[2].cell &&
        same.bodies[2].position==poses.at(other),"same-cell movement lost");
  report("same",same);

  // The centre cell is empty. The first accepted root still blocks this
  // zero-ray request two cells away (combined radii 0.375).
  poses.at(other)[0]=0.25f;
  try {
    owner.select(source,&poses);
    check(false,"empty centre hid a span overlap");
  } catch (const ComposedRefusal &e) {
    check(std::string(e.what())=="SNode full-span fit refused","wrong span refusal");
  }
  auto refused=owner.observe();
  check(refused.generation==same.generation && refused.visits.size()==3 &&
        refused.bodies[2].position==same.bodies[2].position,"span refusal changed publication");
  report("overlap",refused);

  // Neither target had a published occupant. The earlier provisional
  // claim is at z index 31. A later request at z index 32 must see that
  // high bit across the word boundary. Distance sqrt(5)/8 is below 3/8.
  poses.at(root)={-0.5f,0,-0.125f};
  poses.at(other)[0]=-0.25f;
  try {
    owner.select(source,&poses);
    check(false,"provisional claim lost");
  } catch (const ComposedRefusal &e) {
    check(std::string(e.what())=="SNode full-span fit refused","wrong provisional refusal");
  }
  auto provisional=owner.observe();
  check(provisional.generation==same.generation && provisional.visits.size()==3 &&
        provisional.bodies[0].position==same.bodies[0].position,"provisional claim leaked");
  report("provisional",provisional);

  // Try an out-of-window pose. The old mask, claims and tick must survive.
  poses.at(root)={0,0,0};
  poses.at(other)[0]=5;
  try {
    owner.select(source,&poses);
    check(false,"out-of-range cell accepted");
  } catch (const ComposedRefusal &e) {
    check(std::string(e.what())=="primary cell outside study extent","unexpected refusal");
  }
  auto held=owner.observe();
  report("outside",held);
  check(held.tick==same.tick && held.generation==same.generation &&
        held.visits.size()==same.visits.size(),"failed fit changed publication");
  for (std::size_t j=0;j<held.visits.size();++j)
    check(held.visits[j].cell==same.visits[j].cell &&
          held.bodies[j].position==same.bodies[j].position &&
          held.bodies[j].claim==same.bodies[j].claim,"failed fit changed particle");

  // Exchange two occupied cells, then exercise consecutive native loops.
  poses.at(other)[0]=0;
  poses.at(root)[0]=2;
  owner.select(source,&poses);
  auto before=owner.observe();
  check(before.visits.size()==3 && before.visits[0].cell==initial.visits[2].cell &&
        before.visits[2].cell==initial.visits[0].cell,"lost occupant during exchange");
  report("exchange",before);
  for (int tick=0;tick<2;++tick) {
    owner.tick();
    auto after=owner.observe();
    check(after.visits.size()==3,"unexpected particle count");
    for (std::size_t j=0;j<after.visits.size();++j) {
      const auto &prior=before.visits[j],&current=after.visits[j];
      check(current.slot==prior.slot && current.motion==prior.cell &&
            after.bodies[j].claim==before.bodies[j].claim,"motion missed a cell or changed claim");
      const bool occupied=std::any_of(after.visits.begin(),after.visits.end(),
          [&](const auto &v){return v.cell==prior.cell;});
      check(current.occupied==occupied,"wrong prior address occupancy");
    }
    report("tick",after);
    before=std::move(after);
  }

  // Two new cells share one branch, including its high bit. Move the
  // second across the boundary while the first changes cells in place.
  // Only when the first follows may the old branch become inactive.
  auto branch_frame=[&](const char *name,int z0,int z2,int x=40,int y=32){
    auto pose=[&](int z){
      return std::array<float,3>{1+(x-32)*0.125f,(y-32)*0.125f,(z-32)*0.125f};
    };
    poses.at(root)=pose(z0);
    poses.at(other)=pose(z2);
    owner.select(source,&poses);
    auto frame=owner.observe();
    const int row=(x*64+y)*64;
    check(frame.visits.size()==3 && frame.visits[0].cell==row+z0 &&
          frame.visits[1].cell==initial.visits[1].cell && frame.visits[2].cell==row+z2,
          "branch transition lost a particle");
    report(name,frame);
    return frame;
  };
  auto shared=branch_frame("share",31,26);
  // Both masks now contribute to the same branch. The old claims at
  // 31 and 26 are vacated. Only the new provisional 29 blocks 28.
  poses.at(root)={2,0,-0.375f};
  poses.at(other)={2,0,-0.5f};
  try {
    owner.select(source,&poses);
    check(false,"provisional blocker in a published branch lost");
  } catch (const ComposedRefusal &e) {
    check(std::string(e.what())=="SNode full-span fit refused","wrong mixed refusal");
  }
  auto mixed=owner.observe();
  check(mixed.generation==shared.generation && mixed.visits.size()==shared.visits.size(),
        "discard changed the shared publication");
  for (std::size_t j=0;j<shared.visits.size();++j)
    check(mixed.visits[j].cell==shared.visits[j].cell &&
          mixed.bodies[j].position==shared.bodies[j].position &&
          mixed.bodies[j].claim==shared.bodies[j].claim,"discard changed a particle");
  report("mixed",mixed);
  branch_frame("split",28,34);
  branch_frame("leave",39,34);

  // Replace every occupied branch of group 162 without emptying it.
  // Then cross an upper-word boundary to group 159 (bit 31).
  branch_frame("within",39,34,40,47);
  branch_frame("cross",39,34,39,63);
}
