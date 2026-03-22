#pragma once

#include <string>

#include "core/ModuleInstantiation.h"
#include "core/node.h"
#include "geometry/linalg.h"

enum class CadCutterOp {
  CENTROID_CENTER,
  BBOX_CENTER,
  CENTER_ORIGIN,
  AXIS_UP,
  FIT_MAX
};

class CadCutterNode : public AbstractNode
{
public:
  VISITABLE();
  EIGEN_MAKE_ALIGNED_OPERATOR_NEW
  CadCutterNode(const ModuleInstantiation *mi, CadCutterOp op, std::string verbose_name);
  std::string toString() const override;
  std::string name() const override;
  std::string verbose_name() const override;

  CadCutterOp op;
  std::string axis;       // for centroid_center, axis_up: "x", "y", "z"
  double fit_max_target;  // for fit_max: target dimension

private:
  const std::string _name;
};
