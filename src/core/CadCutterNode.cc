/*
 *  OpenSCAD (www.openscad.org)
 *  CadCutter integration - provides geometry-aware transform operations
 *  from the cad_cutter toolkit (centroid_center, bbox_center, center_origin,
 *  axis_up, fit_max).
 *
 *  Unlike standard transforms, these operations compute the transform
 *  dynamically based on the evaluated child geometry (e.g. bounding box center).
 */

#include "core/CadCutterNode.h"

#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "core/Builtins.h"
#include "core/Children.h"
#include "core/ModuleInstantiation.h"
#include "core/Parameters.h"
#include "core/Value.h"
#include "core/module.h"
#include "utils/printutils.h"

// --- builtin module functions ---

static std::shared_ptr<AbstractNode> builtin_centroid_center(
  const ModuleInstantiation *inst, Arguments arguments, const Children& children)
{
  auto node = std::make_shared<CadCutterNode>(inst, CadCutterOp::CENTROID_CENTER, "centroid_center");

  Parameters parameters = Parameters::parse(std::move(arguments), inst->location(), {"axis"});

  node->axis = "";
  if (parameters["axis"].type() == Value::Type::STRING) {
    node->axis = parameters["axis"].toString();
    if (node->axis != "x" && node->axis != "y" && node->axis != "z") {
      LOG(message_group::Warning, inst->location(), parameters.documentRoot(),
          "centroid_center axis must be \"x\", \"y\", or \"z\", got \"%1$s\". Centering all axes.",
          node->axis);
      node->axis = "";
    }
  }

  return children.instantiate(node);
}

static std::shared_ptr<AbstractNode> builtin_bbox_center(
  const ModuleInstantiation *inst, Arguments arguments, const Children& children)
{
  auto node = std::make_shared<CadCutterNode>(inst, CadCutterOp::BBOX_CENTER, "bbox_center");

  Parameters parameters = Parameters::parse(std::move(arguments), inst->location(), {"axis"});

  node->axis = "";
  if (parameters["axis"].type() == Value::Type::STRING) {
    node->axis = parameters["axis"].toString();
    if (node->axis != "x" && node->axis != "y" && node->axis != "z") {
      LOG(message_group::Warning, inst->location(), parameters.documentRoot(),
          "bbox_center axis must be \"x\", \"y\", or \"z\", got \"%1$s\". Centering all axes.",
          node->axis);
      node->axis = "";
    }
  }

  return children.instantiate(node);
}

static std::shared_ptr<AbstractNode> builtin_center_origin(
  const ModuleInstantiation *inst, Arguments arguments, const Children& children)
{
  auto node = std::make_shared<CadCutterNode>(inst, CadCutterOp::CENTER_ORIGIN, "center_origin");
  Parameters::parse(std::move(arguments), inst->location(), {});
  return children.instantiate(node);
}

static std::shared_ptr<AbstractNode> builtin_axis_up(
  const ModuleInstantiation *inst, Arguments arguments, const Children& children)
{
  auto node = std::make_shared<CadCutterNode>(inst, CadCutterOp::AXIS_UP, "axis_up");

  Parameters parameters = Parameters::parse(std::move(arguments), inst->location(), {"axis"});

  node->axis = "z";
  if (parameters["axis"].type() == Value::Type::STRING) {
    node->axis = parameters["axis"].toString();
    if (node->axis != "x" && node->axis != "y" && node->axis != "z") {
      LOG(message_group::Warning, inst->location(), parameters.documentRoot(),
          "axis_up axis must be \"x\", \"y\", or \"z\", got \"%1$s\". Defaulting to \"z\".",
          node->axis);
      node->axis = "z";
    }
  }

  return children.instantiate(node);
}

static std::shared_ptr<AbstractNode> builtin_fit_max(
  const ModuleInstantiation *inst, Arguments arguments, const Children& children)
{
  auto node = std::make_shared<CadCutterNode>(inst, CadCutterOp::FIT_MAX, "fit_max");

  Parameters parameters = Parameters::parse(std::move(arguments), inst->location(), {"size"});

  node->fit_max_target = 100.0;
  if (parameters["size"].type() == Value::Type::NUMBER) {
    parameters["size"].getDouble(node->fit_max_target);
    if (node->fit_max_target <= 0) {
      LOG(message_group::Warning, inst->location(), parameters.documentRoot(),
          "fit_max size must be positive, got %1$s. Defaulting to 100.",
          parameters["size"].toEchoStringNoThrow());
      node->fit_max_target = 100.0;
    }
  }

  return children.instantiate(node);
}

// --- CadCutterNode methods ---

CadCutterNode::CadCutterNode(const ModuleInstantiation *mi, CadCutterOp op, std::string verbose_name)
  : AbstractNode(mi), op(op), fit_max_target(100.0), _name(std::move(verbose_name))
{
}

std::string CadCutterNode::toString() const
{
  std::ostringstream stream;
  stream << _name << "(";
  switch (op) {
  case CadCutterOp::CENTROID_CENTER:
  case CadCutterOp::BBOX_CENTER:
    if (!axis.empty()) stream << "axis=\"" << axis << "\"";
    break;
  case CadCutterOp::CENTER_ORIGIN:
    break;
  case CadCutterOp::AXIS_UP:
    stream << "axis=\"" << axis << "\"";
    break;
  case CadCutterOp::FIT_MAX:
    stream << "size=" << fit_max_target;
    break;
  }
  stream << ")";
  return stream.str();
}

std::string CadCutterNode::name() const
{
  return "cadcutter";
}

std::string CadCutterNode::verbose_name() const
{
  return _name;
}

void register_builtin_cad_cutter()
{
  Builtins::init("centroid_center", new BuiltinModule(builtin_centroid_center),
                 {
                   "centroid_center(axis)",
                 });

  Builtins::init("bbox_center", new BuiltinModule(builtin_bbox_center),
                 {
                   "bbox_center(axis)",
                 });

  Builtins::init("center_origin", new BuiltinModule(builtin_center_origin),
                 {
                   "center_origin()",
                 });

  Builtins::init("axis_up", new BuiltinModule(builtin_axis_up),
                 {
                   "axis_up(axis)",
                 });

  Builtins::init("fit_max", new BuiltinModule(builtin_fit_max),
                 {
                   "fit_max(size)",
                 });
}
