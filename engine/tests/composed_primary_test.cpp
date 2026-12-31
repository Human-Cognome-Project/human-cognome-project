#include "assembly/composed_snode.h"
#include "composed_projection_fixture.h"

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

  // Try an out-of-window pose. The old mask, claims and tick must survive.
  poses.at(other)[0]=5;
  try {
    owner.select(source,&poses);
    check(false,"out-of-range cell accepted");
  } catch (const ComposedRefusal &e) {
    check(std::string(e.what())=="primary cell outside study extent","unexpected refusal");
  }
  auto held=owner.observe();
  check(held.tick==initial.tick && held.generation==initial.generation &&
        held.visits.size()==initial.visits.size(),"failed fit changed publication");
  for (std::size_t j=0;j<held.visits.size();++j)
    check(held.visits[j].cell==initial.visits[j].cell &&
          held.bodies[j].position==initial.bodies[j].position &&
          held.bodies[j].claim==initial.bodies[j].claim,"failed fit changed particle");

  // Exchange two occupied cells, then exercise consecutive native loops.
  poses.at(other)[0]=0;
  poses.at(root)[0]=2;
  owner.select(source,&poses);
  auto before=owner.observe();
  check(before.visits.size()==3 && before.visits[0].cell==initial.visits[2].cell &&
        before.visits[2].cell==initial.visits[0].cell,"lost occupant during exchange");
  for (int tick=0;tick<2;++tick) {
    owner.tick();
    auto after=owner.observe();
    check(after.visits.size()==3,"unexpected particle count");
    for (std::size_t j=0;j<after.visits.size();++j)
      check(after.visits[j].motion==before.visits[j].cell &&
            after.bodies[j].claim==before.bodies[j].claim,"motion missed a cell or changed claim");
    before=std::move(after);
  }
}
